#include <DirectedEdgeItem.h>
#include <Edge.h>
#include <EdgeItem.h>
#include <GraphScene.h>
#include <Node.h>
#include <NodeItem.h>
#include <QGraphicsSceneMouseEvent>
#include <UndirectedEdgeItem.h>

GraphScene::GraphScene(Graph* graph, QObject* parent) : QGraphicsScene(parent), m_graph(graph) {
    setSceneRect(0, 0, 3000, 3000);
}

void GraphScene::setState(GraphScene::State state) {
    m_state = state;
    clearSelectionVisual();
}

void GraphScene::rebuildFromGraph() {
    if(!m_graph)
        return;

    QGraphicsScene::clear();
    m_firstNodeSelect = nullptr;

    std::unordered_map<unsigned, NodeItem*> nodeItems;

    // rebuild cvorova
    for(const auto& [id, _]: m_graph->getNodes()) {
        Node* nodeModel = m_graph->getNode(id);
        if(!nodeModel)
            continue;

        auto* nodeItem = new NodeItem(nodeModel);
        addItem(nodeItem);
        connect(nodeItem, &NodeItem::nodeSelected, this, &GraphScene::onNodeSelectTrigger);
        nodeItems[id] = nodeItem;
    }

    // rebuild grana
    for(const auto& [edgeId, edgeCopy]: m_graph->getEdges()) {
        const unsigned fromId = edgeCopy.startNode();
        const unsigned toId   = edgeCopy.endNode();

        auto itF = nodeItems.find(fromId);
        auto itT = nodeItems.find(toId);
        if(itF == nodeItems.end() || itT == nodeItems.end())
            continue;

        Edge* edgeModel = m_graph->getEdge(fromId, toId);
        if(!edgeModel)
            continue;

        EdgeItem* edgeItem = nullptr;
        if(m_graph->isDirected()) {
            edgeItem = new DirectedEdgeItem(edgeModel, itF->second, itT->second);
        } else {
            edgeItem = new UndirectedEdgeItem(edgeModel, itF->second, itT->second);
        }
        addItem(edgeItem);
        connect(edgeItem, &EdgeItem::edgeSelected, this, &GraphScene::onEdgeSelectTrigger);
    }
}

void GraphScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    const auto     clickPos = event->scenePos();
    QGraphicsItem* item     = itemAt(clickPos, QTransform());

    if(!item && m_state == State::ADD) {
        // addNode(clickPos);
        emit addNodeRequested(clickPos);
        event->accept();
        return;
    }

    QGraphicsScene::mousePressEvent(event);
}

void GraphScene::onNodeSelectTrigger(NodeItem* node) {
    // if(m_state == State::ADD) {
    //     selectNode(node);
    // }

    // if(m_state == State::REMOVE) {
    //     removeNode(node);
    // }

    if(!node || !node->modelNode())
        return;
    const unsigned nodeId = node->modelNode()->getId();

    if(m_state == State::REMOVE) {
        emit removeNodeRequested(nodeId);
        clearSelectionVisual();
        return;
    }

    if(m_firstNodeSelect == nullptr) {
        m_firstNodeSelect = node;
        return;
    }

    if(m_firstNodeSelect == node) {
        clearSelectionVisual();
        return;
    }

    emit addEdgeRequested(m_firstNodeSelect->modelNode()->getId(), nodeId);
    clearSelectionVisual();
}

void GraphScene::onEdgeSelectTrigger(EdgeItem* edge) {
    if(m_state == State::REMOVE) {
        // removeEdge(edge);
        if(edge && edge->modelEdge()) {
            emit removeEdgeRequested(edge->modelEdge()->getId());
        }
        clearSelectionVisual();
    }
}

// void GraphScene::addNode(QPointF position) {
//     Node*     nodeModel = m_graph->addNode(position.x(), position.y());
//     NodeItem* nodeItem  = new NodeItem(nodeModel);
//     addItem(nodeItem);
//     connect(nodeItem, &NodeItem::nodeSelected, this, &GraphScene::onNodeSelectTrigger);

//     if(m_firstNodeSelect) {
//         addEdge(m_firstNodeSelect, nodeItem);
//     }
// }

// void GraphScene::addEdge(NodeItem* source, NodeItem* dest) {
//     unsigned sourceId = source->modelNode()->getId();
//     unsigned destId   = dest->modelNode()->getId();
//     m_graph->addEdge(sourceId, destId);

//     Edge*     edgeModel = m_graph->getEdge(sourceId, destId);
//     EdgeItem* edgeItem  = nullptr;

//     if(m_graph->isDirected()) {
//         edgeItem = new DirectedEdgeItem(edgeModel, source, dest);
//     } else {
//         edgeItem = new UndirectedEdgeItem(edgeModel, source, dest);
//     }

//     addItem(edgeItem);
//     connect(edgeItem, &EdgeItem::edgeSelected, this, &GraphScene::onEdgeSelectTrigger);

//     source->setNodeSelected(false);
//     dest->setNodeSelected(false);
//     m_firstNodeSelect = nullptr;
// }

// void GraphScene::removeEdge(EdgeItem* edge) {
//     m_graph->removeEdge(edge->modelEdge()->getId());
//     delete edge;
// }

// void GraphScene::removeNode(NodeItem* node) {
//     // m_graph->removeNode(node->modelNode()->getId());
//     delete node;
// }

// void GraphScene::selectNode(NodeItem* node) {
//     // node is selected
//     if(m_firstNodeSelect == nullptr) {
//         m_firstNodeSelect = node;
//         return;
//     }

//     // same node is unselected
//     if(m_firstNodeSelect == node) {
//         m_firstNodeSelect = nullptr;
//         return;
//     }

//     // other node is selected
//     addEdge(m_firstNodeSelect, node);
// }

unsigned GraphScene::addNodeAt(const QPointF& position) {
    Node* nodeModel = m_graph->addNode(position.x(), position.y());
    if(!nodeModel)
        return 0;

    NodeItem* nodeItem = new NodeItem(nodeModel);
    addItem(nodeItem);

    connect(nodeItem, &NodeItem::nodeSelected, this, &GraphScene::onNodeSelectTrigger);

    return nodeModel->getId();
}

void GraphScene::addNodeWithId(unsigned id, const QPointF& position) {
    m_graph->addNode(id, position.x(), position.y());
    Node* nodeModel = m_graph->getNode(id);
    if(!nodeModel)
        return;

    NodeItem* nodeItem = new NodeItem(nodeModel);
    addItem(nodeItem);

    connect(nodeItem, &NodeItem::nodeSelected, this, &GraphScene::onNodeSelectTrigger);
}

void GraphScene::removeNodeById(unsigned nodeId) {
    // prvo nadji NodeItem (pre brisanja modela, da znamo sta brisemo sa scene)
    NodeItem* nodeItem = findNodeItem(nodeId);

    // brisi iz modela (ovo ce pozvati removeEdge za incidentne grane u modelu)
    m_graph->removeNode(nodeId);

    // brisi sa scene (NodeItem brise svoje EdgeItem-e)
    if(nodeItem) {
        delete nodeItem;
    }

    clearSelectionVisual();
}

unsigned GraphScene::addEdgeBetween(unsigned fromId, unsigned toId, int weight) {
    NodeItem* fromItem = findNodeItem(fromId);
    NodeItem* toItem   = findNodeItem(toId);

    if(!fromItem || !toItem)
        return 0;

    m_graph->addEdge(fromId, toId, weight);

    Edge* edgeModel = m_graph->getEdge(fromId, toId);
    if(!edgeModel)
        return 0;

    EdgeItem* edgeItem = nullptr;
    if(m_graph->isDirected()) {
        edgeItem = new DirectedEdgeItem(edgeModel, fromItem, toItem);
    } else {
        edgeItem = new UndirectedEdgeItem(edgeModel, fromItem, toItem);
    }

    addItem(edgeItem);
    connect(edgeItem, &EdgeItem::edgeSelected, this, &GraphScene::onEdgeSelectTrigger);

    return edgeModel->getId();
}

void GraphScene::removeEdgeById(unsigned edgeId) {
    EdgeItem* edgeItem = findEdgeItem(edgeId);

    // brisi iz modela
    m_graph->removeEdge(edgeId);

    // brisi sa scene
    if(edgeItem) {
        delete edgeItem;
    }

    clearSelectionVisual();
}

NodeItem* GraphScene::findNodeItem(unsigned nodeId) const {
    const auto all = items();
    for(QGraphicsItem* gi: all) {
        if(auto* ni = dynamic_cast<NodeItem*>(gi)) {
            if(ni->modelNode() && ni->modelNode()->getId() == nodeId) {
                return ni;
            }
        }
    }
    return nullptr;
}

EdgeItem* GraphScene::findEdgeItem(unsigned edgeId) const {
    const auto all = items();
    for(QGraphicsItem* gi: all) {
        if(auto* ei = dynamic_cast<EdgeItem*>(gi)) {
            if(ei->modelEdge() && ei->modelEdge()->getId() == edgeId) {
                return ei;
            }
        }
    }
    return nullptr;
}

void GraphScene::clearSelectionVisual() {
    if(m_firstNodeSelect) {
        m_firstNodeSelect->setNodeSelected(false);
        m_firstNodeSelect = nullptr;
    }

    // ocisti i selekciju na svim node-ovima (da ne ostane crveno)
    const auto all = items();
    for(QGraphicsItem* gi: all) {
        if(auto* ni = dynamic_cast<NodeItem*>(gi)) {
            ni->setNodeSelected(false);
        }
    }
}
