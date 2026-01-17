#include <EditableTextItem.h>
#include <QKeyEvent>
#include <QTextCursor>

EditableTextItem::EditableTextItem(QGraphicsItem* parent) : QGraphicsTextItem(parent) {
    QTextOption opt;
    opt.setAlignment(Qt::AlignCenter);
    opt.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    document()->setDefaultTextOption(opt);
}

QString EditableTextItem::oldText() const {
    return m_oldText;
}

void EditableTextItem::setOldText(const QString& newOldText) {
    m_oldText = newOldText;
}

void EditableTextItem::startEditing() {
    m_oldText = toPlainText();
    setTextInteractionFlags(Qt::TextEditorInteraction);
    setFocus();

    QTextCursor c = textCursor();
    c.select(QTextCursor::Document);
    setTextCursor(c);

    emit setEditGraphSceneState(true);
}

void EditableTextItem::focusOutEvent(QFocusEvent* event) {
    finishEditing(true);
}

void EditableTextItem::keyPressEvent(QKeyEvent* event) {
    if(event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        finishEditing(true);
        return;
    }

    if(event->key() == Qt::Key_Escape) {
        finishEditing(false);
        return;
    }

    QGraphicsTextItem::keyPressEvent(event);
}

bool EditableTextItem::sceneEvent(QEvent* event) {
    if(event->type() == QEvent::GraphicsSceneMousePress && hasFocus()) {
        finishEditing(true);
    }

    return QGraphicsTextItem::sceneEvent(event);
}

void EditableTextItem::finishEditing(bool commit) {
    QTextCursor c = textCursor();
    c.clearSelection();
    setTextCursor(c);

    setTextInteractionFlags(Qt::NoTextInteraction);
    clearFocus();

    if(!commit) {
        setPlainText(m_oldText);
    } else {
        emit textCommited(toPlainText());
    }

    emit setEditGraphSceneState(false);
    centerText();
}

void EditableTextItem::centerText() {
    QRectF r = boundingRect();
    setPos(-r.width() / 2, -r.height() / 2);
}
