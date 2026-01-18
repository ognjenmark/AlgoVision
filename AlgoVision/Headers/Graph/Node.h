#ifndef NODE_H
#define NODE_H

#include <QString>
#include <iostream>

#include "Observable.h"

enum class NodeState {
    Default,
    Active,  // InProcess -> trenutno se obradjuje
    Visited, // posecen -> obradjen
    InPath,
    TopologicalOrder,
    AssignedComponent
};

class Node : public Observable<Node> {
public:
    explicit Node(unsigned, const QString&, double = 0.0, double = 0.0);
    explicit Node(unsigned, double = 0.0, double = 0.0);
    ~Node() = default;

    unsigned                         getId() const;
    const std::pair<double, double>& getPosition() const;
    NodeState                        getState() const;

    void setPosition(double, double);
    void setState(NodeState);

    friend std::ostream& operator<<(std::ostream&, const Node&);

    QString getName() const;
    void    setName(const QString& newName);

private:
    unsigned                  m_id;
    QString                   m_name;
    std::pair<double, double> m_position; // x, y koordinata cvora
    NodeState                 m_state = NodeState::Default;
};

std::ostream& operator<<(std::ostream&, const Node&);

#endif // NODE_H
