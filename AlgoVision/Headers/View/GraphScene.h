#ifndef GRAPHSCENE_H
#define GRAPHSCENE_H

#include <QGraphicsScene>

#include "Graph.h"
#include "NodeItem.h"

class GraphScene : public QGraphicsScene {
public:
    explicit GraphScene(Graph*, QObject* = nullptr);

    enum class State { ADD, REMOVE, EDIT };

    void setState(GraphScene::State);
    void resetScene();

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent*) override;
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent* event) override;

private slots:
    void onNodeSelectTrigger(NodeItem*);
    void onEdgeSelectTrigger(EdgeItem*);

    // reacts to editabletextitem scene change
    void setEditGraphSceneTrigger(bool edit, EditableTextItem* label = nullptr);

private:
    NodeItem*         m_firstNodeSelect {nullptr};
    EditableTextItem* m_editLabel {nullptr};
    State             m_state {State::ADD};
    Graph*            m_graph {nullptr};

    void addNode(QPointF);
    void removeNode(NodeItem*);
    void selectNode(NodeItem*);
    void addEdge(NodeItem*, NodeItem*);
    void removeEdge(EdgeItem*);
};

#endif // GRAPHSCENE_H
