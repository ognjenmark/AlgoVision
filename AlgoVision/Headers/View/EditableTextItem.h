#ifndef EDITABLE_TEXTITEM_H
#define EDITABLE_TEXTITEM_H

#include <QGraphicsTextItem>

class EditableTextItem : public QGraphicsTextItem {
    Q_OBJECT

public:
    EditableTextItem(QGraphicsItem* parent = nullptr);

    QString oldText() const;
    void    setOldText(const QString& newOldText);

    void startEditing();

protected:
    void focusOutEvent(QFocusEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    bool sceneEvent(QEvent* event) override;

signals:
    void textCommited(const QString& text);

private:
    QString m_oldText;

    void finishEditing(bool commit);
};

#endif
