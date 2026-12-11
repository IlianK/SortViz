#ifndef SOUNDENGINE_H
#define SOUNDENGINE_H

#include <QObject>
#include <memory>

// Plays short tones whose pitch follows a bar's value.
// Without Qt Multimedia at build time, every call is a no-op.
class SoundEngine : public QObject
{
    Q_OBJECT
public:
    explicit SoundEngine(QObject *parent = nullptr);
    ~SoundEngine() override;

    static bool isAvailable();

    void setEnabled(bool enabled);
    bool isEnabled() const { return enabled; }

    // Queues a tone for 'value' in [1, maxValue]: low values = low pitch
    void playValue(int value, int maxValue);

private:
    struct Impl;
    std::unique_ptr<Impl> d;
    bool enabled = false;
};

#endif // SOUNDENGINE_H
