#ifndef EDITABLE_TEXTITEM_H
#define EDITABLE_TEXTITEM_H

#include <QGraphicsTextItem>

class EditableTextItem : public QGraphicsTextItem {
    Q_OBJECT

public:
    explicit EditableTextItem(QGraphicsItem* parent = nullptr);

    QString oldText() const;
    void    setOldText(const QString& newOldText);

    void startEditing();
    void centerText();

protected:
    void focusOutEvent(QFocusEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    bool sceneEvent(QEvent* event) override;

signals:
    void textCommited(const QString& text);

    // notify graphscene if it's EDIT state or not (then it's ADD state)
    void setEditGraphSceneState(bool edit);

private:
    QString m_oldText;

    void finishEditing(bool commit);
};

#endif
