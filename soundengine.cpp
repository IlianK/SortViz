#include "soundengine.h"

#ifdef SORTVIZ_HAS_SOUND

#include <QAudioFormat>
#include <QIODevice>
#include <QVector>
#include <QtMath>
#include <QtGlobal>
#include <algorithm>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QAudioSink>
#include <QMediaDevices>
using AudioOutput = QAudioSink;
#else
#include <QAudioOutput>
using AudioOutput = QAudioOutput;
#endif

namespace {
constexpr int kSampleRate = 44100;
constexpr int kToneMs = 70;
constexpr int kMaxVoices = 12;
constexpr double kMinFreq = 120.0;
constexpr double kMaxFreq = 1200.0;

// Mixes short triangle-wave tones into a 16-bit mono PCM stream (pull mode)
class ToneGenerator : public QIODevice
{
public:
    void addTone(double freq)
    {
        if (voices.size() >= kMaxVoices)
            voices.removeFirst();
        const int length = kSampleRate * kToneMs / 1000;
        voices.append({freq, 0.0, length, length});
    }

    void clear() { voices.clear(); }

    bool isSequential() const override { return true; }
    qint64 bytesAvailable() const override { return 1 << 16; }

protected:
    qint64 readData(char *data, qint64 maxlen) override
    {
        const qint64 samples = maxlen / qint64(sizeof(qint16));
        auto *out = reinterpret_cast<qint16 *>(data);
        const int attack = kSampleRate / 500;   // 2 ms fade-in avoids clicks
        const double gain = 0.18 / qSqrt(qMax(1, voices.size()));   // many tones must not clip

        for (qint64 s = 0; s < samples; ++s) {
            double mix = 0.0;
            for (Voice &v : voices) {
                if (v.left <= 0) continue;
                const int pos = v.length - v.left;
                const double env = pos < attack ? double(pos) / attack
                                                : double(v.left) / (v.length - attack);
                const double tri = 4.0 * qAbs(v.phase - 0.5) - 1.0;
                mix += gain * env * tri;
                v.phase += v.freq / kSampleRate;
                if (v.phase >= 1.0) v.phase -= 1.0;
                --v.left;
            }
            out[s] = qint16(qBound(-1.0, mix, 1.0) * 32767.0);
        }

        voices.erase(std::remove_if(voices.begin(), voices.end(),
                                    [](const Voice &v) { return v.left <= 0; }),
                     voices.end());
        return samples * qint64(sizeof(qint16));
    }

    qint64 writeData(const char *, qint64) override { return -1; }

private:
    struct Voice {
        double freq;
        double phase;
        int left;     // samples remaining
        int length;   // total samples
    };
    QVector<Voice> voices;
};

QAudioFormat makeFormat()
{
    QAudioFormat format;
    format.setSampleRate(kSampleRate);
    format.setChannelCount(1);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    format.setSampleFormat(QAudioFormat::Int16);
#else
    format.setSampleSize(16);
    format.setSampleType(QAudioFormat::SignedInt);
    format.setByteOrder(QAudioFormat::LittleEndian);
    format.setCodec("audio/pcm");
#endif
    return format;
}
} // namespace

struct SoundEngine::Impl {
    ToneGenerator generator;
    std::unique_ptr<AudioOutput> output;
};

SoundEngine::SoundEngine(QObject *parent)
    : QObject(parent), d(std::make_unique<Impl>())
{
    d->generator.open(QIODevice::ReadOnly);
}

SoundEngine::~SoundEngine()
{
    if (d->output) d->output->stop();
}

bool SoundEngine::isAvailable() { return true; }

void SoundEngine::setEnabled(bool on)
{
    if (on == enabled) return;
    enabled = on;
    if (on) {
        if (!d->output) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            d->output = std::make_unique<AudioOutput>(QMediaDevices::defaultAudioOutput(), makeFormat());
#else
            d->output = std::make_unique<AudioOutput>(makeFormat());
#endif
            d->output->setBufferSize(kSampleRate * int(sizeof(qint16)) / 20);   // ~50 ms latency
        }
        d->generator.clear();
        d->output->start(&d->generator);
    } else if (d->output) {
        d->output->stop();
        d->generator.clear();
    }
}

void SoundEngine::playValue(int value, int maxValue)
{
    if (!enabled || maxValue <= 0) return;
    const double t = qBound(0.0, double(value) / maxValue, 1.0);
    d->generator.addTone(kMinFreq * qPow(kMaxFreq / kMinFreq, t));
}

#else // no Qt Multimedia

struct SoundEngine::Impl {};

SoundEngine::SoundEngine(QObject *parent) : QObject(parent) {}
SoundEngine::~SoundEngine() = default;
bool SoundEngine::isAvailable() { return false; }
void SoundEngine::setEnabled(bool) {}
void SoundEngine::playValue(int, int) {}

#endif
