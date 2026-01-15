#ifndef GRAPHSCENE_H
#define GRAPHSCENE_H

#include <Graph.h>
#include <NodeItem.h>
#include <QGraphicsScene>

class NodeItem;
class EdgeItem;

class GraphScene : public QGraphicsScene {
    Q_OBJECT

public:
    explicit GraphScene(Graph*, QObject* = nullptr);

    enum class State { ADD, REMOVE };

    void setState(GraphScene::State);

    void rebuildFromGraph();

    unsigned addNodeAt(const QPointF&);
    void     addNodeWithId(unsigned, const QPointF&);
    void     removeNodeById(unsigned);

    unsigned addEdgeBetween(unsigned, unsigned, int weight = 1);
    void     removeEdgeById(unsigned);

signals:
    // request (scena trazi, GraphEditor pravi QUndoCommand)
    void addNodeRequested(const QPointF&);
    void removeNodeRequested(unsigned);
    void addEdgeRequested(unsigned, unsigned);
    void removeEdgeRequested(unsigned);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent*) override;

private slots:
    void onNodeSelectTrigger(NodeItem*);
    void onEdgeSelectTrigger(EdgeItem*);

private:
    NodeItem* m_firstNodeSelect {nullptr};
    State     m_state {State::ADD};
    Graph*    m_graph {nullptr};

    // void addNode(QPointF);
    // void removeNode(NodeItem*);
    // void selectNode(NodeItem*);
    // void addEdge(NodeItem*, NodeItem*);
    // void removeEdge(EdgeItem*);
    NodeItem* findNodeItem(unsigned) const;
    EdgeItem* findEdgeItem(unsigned) const;
    void      clearSelectionVisual();
};

#endif // GRAPHSCENE_H
