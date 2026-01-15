#ifndef GRAPHEDITOR_H
#define GRAPHEDITOR_H

#include <Graph.h>
#include <GraphScene.h>
#include <QGraphicsView>
#include <QWidget>
#include <memory>

class QUndoStack;
class GraphEditTab;
class QLabel;
class QGraphicsView;

class Graph;
class GraphScene;

class GraphEditor : public QWidget {
    Q_OBJECT

public:
    explicit GraphEditor(QWidget* = nullptr);
    ~GraphEditor() override;

    std::shared_ptr<Graph> graph() const;
    void                   setGraph(const std::shared_ptr<Graph>&);

private slots:
    void onAddRequestTrigger();
    void onRemoveRequestTrigger();
    void onAddNodeRequested(const QPointF&);
    void onRemoveNodeRequested(unsigned);
    void onAddEdgeRequested(unsigned, unsigned);
    void onRemoveEdgeRequested(unsigned);

private:
    QUndoStack*    m_undoStack       = nullptr;
    GraphEditTab*  m_editTab         = nullptr;
    QLabel*        m_leftPlaceholder = nullptr;
    QGraphicsView* m_view            = nullptr;
    GraphScene*    m_scene           = nullptr;
    // Graph*         m_graph           = nullptr;
    std::shared_ptr<Graph> m_graph;
};

#endif // GRAPHEDITOR_H
