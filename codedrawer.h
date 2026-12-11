#ifndef CODEDRAWER_H
#define CODEDRAWER_H

#include <QWidget>

class CodeView;
class QAbstractButton;
class QPropertyAnimation;

// Collapsible panel that slides over the right edge of its host widget,
// so opening it never resizes the content underneath.
class CodeDrawer : public QWidget
{
    Q_OBJECT
public:
    explicit CodeDrawer(QWidget *host);

    void setCode(const QString &title, const QStringList &lines);
    void setCurrentLine(int line);

    bool isExpanded() const { return expanded; }
    void setExpanded(bool expand, bool animate = true);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QWidget *host;
    CodeView *view;
    QAbstractButton *handle;
    QPropertyAnimation *slide;
    bool expanded = true;

    int panelWidth() const;
    QPoint targetPos() const;
    void relayout();
};

#endif // CODEDRAWER_H
