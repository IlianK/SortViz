#pragma once
#include <QObject>
#include <QVector>
#include <QString>
#include <QStringList>
#include <QtGlobal>

class Algorithm : public QObject
{
    Q_OBJECT
public:
    explicit Algorithm(QObject* parent = nullptr) : QObject(parent) {}
    ~Algorithm() override = default;

    virtual QString name() const = 0;

    // Attaches the array to sort and resets the algorithm.
    virtual void attach(QVector<int>* data) {
        arr = data;
        reset();
    }

    // Reset internal state so the algorithm can run again on the attached data.
    // Implementations must call resetStats().
    virtual void reset() = 0;

    // Perform ONE elementary step. Return true if the whole sort is finished.
    virtual bool step() = 0;

    // Pseudocode for the code view; currentLine() is the line the last step executed
    virtual QStringList pseudocode() const = 0;
    int currentLine() const { return m_line; }

    qint64 comparisons() const { return m_comparisons; }
    qint64 accesses()   const { return m_accesses;   }

signals:
    // Emitted when the algorithm touches the array (to trigger paint/highlight).
    // Pass -1 for an unused index.
    void indicesTouched(int a, int b);

protected:
    QVector<int>* arr = nullptr;
    qint64 m_comparisons = 0;
    qint64 m_accesses = 0;
    int m_line = -1;

    inline void resetStats() {
        m_comparisons = 0;
        m_accesses = 0;
        m_line = -1;
    }

    inline int size() const { return arr ? arr->size() : 0; }

    inline int read(int i) {
        ++m_accesses;
        return (*arr)[i];
    }

    inline void write(int i, int value) {
        ++m_accesses;
        (*arr)[i] = value;
        emit indicesTouched(i, -1);
    }

    inline void compareTick() { ++m_comparisons; }

    // Compare arr[i] > arr[j], counting one comparison and two reads.
    inline bool greater(int i, int j) {
        compareTick();
        emit indicesTouched(i, j);
        return read(i) > read(j);
    }

    inline void swapValues(int i, int j) {
        // 2 reads + 2 writes
        ++m_accesses; const int a = (*arr)[i];
        ++m_accesses; const int b = (*arr)[j];
        ++m_accesses; (*arr)[i] = b;
        ++m_accesses; (*arr)[j] = a;
        emit indicesTouched(i, j);
    }
};
