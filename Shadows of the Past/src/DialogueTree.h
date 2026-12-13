#pragma once
#include <string>
#include <vector>

struct DialogueOption {
    std::string text;
    int         nextNode = -1;
    std::string setFlag;
    std::string giveItem;
};

struct DialogueNode {
    std::string                 text;
    std::vector<DialogueOption> options;
};

struct DialogueTree {
    std::vector<DialogueNode> nodes;
    int  currentNode = 0;
    bool active = false;

    void start() { currentNode = 0; active = true; }
    void close() { active = false; }

    const DialogueNode& node() const {
        static DialogueNode empty;
        if (currentNode < 0 || currentNode >= (int)nodes.size())
            return empty;
        return nodes[currentNode];
    }

    void addNode(const std::string& text,
        std::vector<DialogueOption> opts = {}) {
        DialogueNode n;
        n.text = text;
        n.options = opts;
        nodes.push_back(n);
    }
};