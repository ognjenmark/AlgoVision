#include "GraphEditor.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QSplitter>
#include <QTabWidget>
#include <QUndoCommand>
#include <QUndoStack>
#include <UnweightedDirectedGraph.h>
#include <UnweightedUndirectedGraph.h>
#include <functional>
#include <memory>
#include <vector>

#include "AlgorithmTab.h"
#include "Edge.h"
#include "Graph.h"
#include "GraphEditTab.h"
#include "GraphScene.h"
#include "Node.h"

namespace {
    struct EdgeSnapshot {
        unsigned from = 0; // ima vec m_from?
        unsigned to   = 0;
        int      w    = 1;
    };

    class AddNodeCommand : public QUndoCommand {
    public:
        AddNodeCommand(GraphScene* scene, const QPointF& pos) : m_scene(scene), m_pos(pos) {
            setText("Add node");
        }

        void redo() override {
            if(!m_scene)
                return;

            if(!m_hasId) {
                m_nodeId = m_scene->addNodeAt(m_pos);
                m_hasId  = true;
            } else {
                m_scene->addNodeWithId(m_nodeId, m_pos);
            }
        }

        void undo() override {
            if(!m_scene || !m_hasId)
                return;
            m_scene->removeNodeById(m_nodeId);
        }

    private:
        GraphScene* m_scene = nullptr;
        QPointF     m_pos;

        bool     m_hasId  = false;
        unsigned m_nodeId = 0;
    };

    class RemoveNodeCommand : public QUndoCommand {
    public:
        RemoveNodeCommand(GraphScene* scene, Graph* graph, unsigned nodeId)
            : m_scene(scene), m_graph(graph), m_nodeId(nodeId) {
            setText("Remove node");

            // snapshot pozicije i incidentnih grana (pre brisanja)
            if(m_graph) {
                if(const Node* n = m_graph->getNode(m_nodeId)) {
                    auto p = n->getPosition();
                    m_pos  = QPointF(p.first, p.second);
                }

                const auto edges = m_graph->getEdges();
                for(const auto& [_, e]: edges) {
                    if(e.startNode() == m_nodeId || e.endNode() == m_nodeId) {
                        EdgeSnapshot s;
                        s.from = e.startNode();
                        s.to   = e.endNode();
                        s.w    = e.getWeight();
                        m_edges.push_back(s);
                    }
                }
            }
        }

        void redo() override {
            if(!m_scene)
                return;
            m_scene->removeNodeById(m_nodeId);
        }

        void undo() override {
            if(!m_scene)
                return;

            m_scene->addNodeWithId(m_nodeId, m_pos);

            // vrati incidentne grane
            for(const auto& e: m_edges) {
                // oba cvora moraju da postoje (drugi cvor postoji, ovaj smo upravo vratili)
                m_scene->addEdgeBetween(e.from, e.to, e.w);
            }
        }

    private:
        GraphScene* m_scene = nullptr;
        Graph*      m_graph = nullptr;

        unsigned m_nodeId = 0;
        QPointF  m_pos;

        std::vector<EdgeSnapshot> m_edges;
    };

    class AddEdgeCommand : public QUndoCommand {
    public:
        AddEdgeCommand(GraphScene* scene, unsigned fromId, unsigned toId, int w = 1)
            : m_scene(scene), m_from(fromId), m_to(toId), m_w(w) {
            setText("Add edge");
        }

        void redo() override {
            if(!m_scene)
                return;
            m_edgeId = m_scene->addEdgeBetween(m_from, m_to, m_w);
        }

        void undo() override {
            if(!m_scene)
                return;
            if(m_edgeId != 0) {
                m_scene->removeEdgeById(m_edgeId);
            }
        }

    private:
        GraphScene* m_scene = nullptr;
        unsigned    m_from  = 0;
        unsigned    m_to    = 0;
        int         m_w     = 1;

        unsigned m_edgeId = 0;
    };

    class RemoveEdgeCommand : public QUndoCommand {
    public:
        RemoveEdgeCommand(GraphScene* scene, Graph* graph, unsigned edgeId)
            : m_scene(scene), m_graph(graph), m_edgeId(edgeId) {
            setText("Remove edge");

            if(m_graph) {
                const auto edges = m_graph->getEdges();
                auto       it    = edges.find(m_edgeId);
                if(it != edges.end()) {
                    const auto& e = it->second;
                    m_from        = e.startNode();
                    m_to          = e.endNode();
                    m_w           = e.getWeight();
                }
            }
        }

        void redo() override {
            if(!m_scene)
                return;
            if(m_edgeId != 0) {
                m_scene->removeEdgeById(m_edgeId);
            }
        }

        void undo() override {
            if(!m_scene)
                return;

            unsigned newId = m_scene->addEdgeBetween(m_from, m_to, m_w);
            if(newId != 0) {
                m_edgeId = newId;
            }
        }

    private:
        GraphScene* m_scene = nullptr;
        Graph*      m_graph = nullptr;

        unsigned m_edgeId = 0;
        unsigned m_from   = 0;
        unsigned m_to     = 0;
        int      m_w      = 1;
    };

} // namespace

GraphEditor::GraphEditor(QWidget* parent) : QWidget(parent) {

    // m_graph = new UnweightedDirectedGraph();
    m_graph = std::make_shared<UnweightedDirectedGraph>();

    m_undoStack = new QUndoStack(this);

    // main splitter for the left and right page sides
    QSplitter* splitter = new QSplitter(Qt::Horizontal, this);

    // m_scene = new GraphScene(m_graph, splitter);
    m_scene = new GraphScene(m_graph.get(), splitter);
    m_view  = new QGraphicsView(splitter);
    m_view->setScene(m_scene);
    splitter->addWidget(m_view);

    // right side
    QTabWidget* rightTabs = new QTabWidget(splitter);

    // rightTabs->addTab(new GraphEditTab(rightTabs), "graph edit");
    m_editTab = new GraphEditTab(rightTabs);

    rightTabs->addTab(m_editTab, "graph edit");
    rightTabs->addTab(new AlgorithmTab(rightTabs), "algorithm");

    splitter->addWidget(rightTabs);

    // 80% left, 20% right
    splitter->setStretchFactor(0, 8);
    splitter->setStretchFactor(1, 2);

    // layout for the whole GraphEditor
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->addWidget(splitter);

    // undo/redo dugmici
    connect(m_editTab, &GraphEditTab::undoRequested, m_undoStack, &QUndoStack::undo);
    connect(m_editTab, &GraphEditTab::redoRequested, m_undoStack, &QUndoStack::redo);

    connect(m_undoStack, &QUndoStack::canUndoChanged, m_editTab, &GraphEditTab::setUndoEnabled);
    connect(m_undoStack, &QUndoStack::canRedoChanged, m_editTab, &GraphEditTab::setRedoEnabled);

    // modovi
    connect(m_editTab, &GraphEditTab::addRequested, this, &GraphEditor::onAddRequestTrigger);
    connect(m_editTab, &GraphEditTab::removeRequested, this, &GraphEditor::onRemoveRequestTrigger);

    // scene request u push komande
    connect(m_scene, &GraphScene::addNodeRequested, this, &GraphEditor::onAddNodeRequested);
    connect(m_scene, &GraphScene::removeNodeRequested, this, &GraphEditor::onRemoveNodeRequested);

    connect(m_scene, &GraphScene::addEdgeRequested, this, &GraphEditor::onAddEdgeRequested);
    connect(m_scene, &GraphScene::removeEdgeRequested, this, &GraphEditor::onRemoveEdgeRequested);
}

GraphEditor::~GraphEditor() {
    // delete m_graph;
}

void GraphEditor::onAddRequestTrigger() {
    m_scene->setState(GraphScene::State::ADD);
}

void GraphEditor::onRemoveRequestTrigger() {
    m_scene->setState(GraphScene::State::REMOVE);
}

void GraphEditor::onAddNodeRequested(const QPointF& pos) {
    m_undoStack->push(new AddNodeCommand(m_scene, pos));
}

void GraphEditor::onRemoveNodeRequested(unsigned nodeId) {
    // m_undoStack->push(new RemoveNodeCommand(m_scene, m_graph, nodeId));
    m_undoStack->push(new RemoveNodeCommand(m_scene, m_graph.get(), nodeId));
}

void GraphEditor::onAddEdgeRequested(unsigned fromId, unsigned toId) {
    m_undoStack->push(new AddEdgeCommand(m_scene, fromId, toId, 1));
}

void GraphEditor::onRemoveEdgeRequested(unsigned edgeId) {
    // m_undoStack->push(new RemoveEdgeCommand(m_scene, m_graph, edgeId));
    m_undoStack->push(new RemoveEdgeCommand(m_scene, m_graph.get(), edgeId));
}

std::shared_ptr<Graph> GraphEditor::graph() const {
    return m_graph;
}

void GraphEditor::setGraph(const std::shared_ptr<Graph>& graph) {
    if(!graph)
        return;
    m_graph = graph;

    // komande su vezane za stari model/iteme ide reset
    if(m_undoStack) {
        m_undoStack->clear();
    }

    // najbezbednije je da nova scena bude vezana za novi graf
    if(m_scene) {
        delete m_scene;
        m_scene = nullptr;
    }
    m_scene = new GraphScene(m_graph.get(), this);
    m_view->setScene(m_scene);

    // ponovo povezi request signale - push komandi (undo/redo)
    connect(m_scene, &GraphScene::addNodeRequested, this, &GraphEditor::onAddNodeRequested);
    connect(m_scene, &GraphScene::removeNodeRequested, this, &GraphEditor::onRemoveNodeRequested);
    connect(m_scene, &GraphScene::addEdgeRequested, this, &GraphEditor::onAddEdgeRequested);
    connect(m_scene, &GraphScene::removeEdgeRequested, this, &GraphEditor::onRemoveEdgeRequested);

    // nacrtaj sve iz modela
    m_scene->setState(GraphScene::State::ADD);
    m_scene->rebuildFromGraph();

    QRectF r = m_scene->itemsBoundingRect();
    if(r.isValid()) {
        m_view->centerOn(r.center());
    }
}
