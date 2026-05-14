#include <iostream>
#include <vector>
#include <memory>
#include <string>

class GraphicElement {
private:
    static int nextId;

protected:
    int id;
    int x;
    int y;

public:
    GraphicElement(int x, int y) : id(++nextId), x(x), y(y) {}

    virtual ~GraphicElement() = default;

    int getId() const {
        return id;
    }

    int getX() const {
        return x;
    }

    int getY() const {
        return y;
    }

    void setPosition(int newX, int newY) {
        x = newX;
        y = newY;
    }

    virtual std::string getName() const = 0;
    virtual std::shared_ptr<GraphicElement> clone() const = 0;
    virtual void print(int depth = 0) const = 0;
    virtual void collect(std::vector<GraphicElement*>& result) = 0;
    virtual bool containsPoint(int px, int py, int parentX = 0, int parentY = 0) const = 0;

    virtual GraphicElement* findDeepestAt(int px, int py, int parentX = 0, int parentY = 0) {
        if (containsPoint(px, py, parentX, parentY)) {
            return this;
        }

        return nullptr;
    }
};

int GraphicElement::nextId = 0;

class Circle : public GraphicElement {
private:
    int radius;

public:
    Circle(int x, int y, int radius)
        : GraphicElement(x, y), radius(radius) {}

    std::string getName() const override {
        return "Circle";
    }

    std::shared_ptr<GraphicElement> clone() const override {
        return std::make_shared<Circle>(getX(), getY(), radius);
    }

    bool containsPoint(int px, int py, int parentX = 0, int parentY = 0) const override {
        int centerX = parentX + getX();
        int centerY = parentY + getY();

        int dx = px - centerX;
        int dy = py - centerY;

        return dx * dx + dy * dy <= radius * radius;
    }

    void print(int depth = 0) const override {
        std::string prefix(depth, '+');

        std::cout << prefix << "Circle id=" << getId()
                  << " (" << getX() << ", " << getY() << ") R="
                  << radius << std::endl;
    }

    void collect(std::vector<GraphicElement*>& result) override {
        result.push_back(this);
    }
};

class Rectangle : public GraphicElement {
private:
    int width;
    int height;

public:
    Rectangle(int x, int y, int width, int height)
        : GraphicElement(x, y), width(width), height(height) {}

    std::string getName() const override {
        return "Rectangle";
    }

    std::shared_ptr<GraphicElement> clone() const override {
        return std::make_shared<Rectangle>(getX(), getY(), width, height);
    }

    bool containsPoint(int px, int py, int parentX = 0, int parentY = 0) const override {
        int left = parentX + getX();
        int top = parentY + getY();

        return px >= left && px <= left + width &&
               py >= top && py <= top + height;
    }

    void print(int depth = 0) const override {
        std::string prefix(depth, '+');

        std::cout << prefix << "Rectangle id=" << getId()
                  << " (" << getX() << ", " << getY() << ") "
                  << width << "*" << height << std::endl;
    }

    void collect(std::vector<GraphicElement*>& result) override {
        result.push_back(this);
    }
};

class Group : public GraphicElement {
private:
    std::vector<std::shared_ptr<GraphicElement>> elements;

public:
    Group(int x, int y) : GraphicElement(x, y) {}

    std::string getName() const override {
        return "Group";
    }

    void add(std::shared_ptr<GraphicElement> element) {
        elements.push_back(element);
    }

    GraphicElement* findById(int searchId) {
        if (getId() == searchId) {
            return this;
        }

        for (auto& element : elements) {
            if (element->getId() == searchId) {
                return element.get();
            }

            Group* group = dynamic_cast<Group*>(element.get());

            if (group != nullptr) {
                GraphicElement* found = group->findById(searchId);

                if (found != nullptr) {
                    return found;
                }
            }
        }

        return nullptr;
    }

    Group* findGroupById(int searchId) {
        if (getId() == searchId) {
            return this;
        }

        for (auto& element : elements) {
            Group* group = dynamic_cast<Group*>(element.get());

            if (group != nullptr) {
                Group* found = group->findGroupById(searchId);

                if (found != nullptr) {
                    return found;
                }
            }
        }

        return nullptr;
    }

    std::shared_ptr<GraphicElement> removeById(int searchId) {
        for (auto it = elements.begin(); it != elements.end(); ++it) {
            if ((*it)->getId() == searchId) {
                auto removed = *it;
                elements.erase(it);
                return removed;
            }
        }

        for (auto& element : elements) {
            Group* group = dynamic_cast<Group*>(element.get());

            if (group != nullptr) {
                auto removed = group->removeById(searchId);

                if (removed != nullptr) {
                    return removed;
                }
            }
        }

        return nullptr;
    }

    std::shared_ptr<GraphicElement> clone() const override {
        auto newGroup = std::make_shared<Group>(getX(), getY());

        for (const auto& element : elements) {
            newGroup->add(element->clone());
        }

        return newGroup;
    }

    bool containsPoint(int px, int py, int parentX = 0, int parentY = 0) const override {
        int globalX = parentX + getX();
        int globalY = parentY + getY();

        for (const auto& element : elements) {
            if (element->containsPoint(px, py, globalX, globalY)) {
                return true;
            }
        }

        return false;
    }

    GraphicElement* findDeepestAt(int px, int py, int parentX = 0, int parentY = 0) override {
        int globalX = parentX + getX();
        int globalY = parentY + getY();

        for (auto it = elements.rbegin(); it != elements.rend(); ++it) {
            GraphicElement* found = (*it)->findDeepestAt(px, py, globalX, globalY);

            if (found != nullptr) {
                return found;
            }
        }

        if (containsPoint(px, py, parentX, parentY)) {
            return this;
        }

        return nullptr;
    }

    void print(int depth = 0) const override {
        std::string prefix(depth, '+');

        std::cout << prefix << "Group id=" << getId()
                  << " (" << getX() << ", " << getY() << ")" << std::endl;

        for (const auto& element : elements) {
            element->print(depth + 1);
        }
    }

    void collect(std::vector<GraphicElement*>& result) override {
        result.push_back(this);

        for (auto& element : elements) {
            element->collect(result);
        }
    }
};

class Command {
public:
    virtual ~Command() = default;

    virtual void execute(Group& root) = 0;
    virtual void undo(Group& root) = 0;
};

class MoveCommand : public Command {
private:
    int elementId;
    int oldX;
    int oldY;
    int newX;
    int newY;

public:
    MoveCommand(int elementId, int newX, int newY)
        : elementId(elementId), oldX(0), oldY(0), newX(newX), newY(newY) {}

    void execute(Group& root) override {
        GraphicElement* element = root.findById(elementId);

        if (element != nullptr) {
            oldX = element->getX();
            oldY = element->getY();
            element->setPosition(newX, newY);
        }
    }

    void undo(Group& root) override {
        GraphicElement* element = root.findById(elementId);

        if (element != nullptr) {
            element->setPosition(oldX, oldY);
        }
    }
};

class Editor {
private:
    Group root;
    std::vector<std::shared_ptr<Command>> undoStack;
    std::vector<std::shared_ptr<Command>> redoStack;

public:
    Editor() : root(0, 0) {}

    int getRootId() const {
        return root.getId();
    }

    int addCircle(int x, int y, int radius, int groupId) {
        auto circle = std::make_shared<Circle>(x, y, radius);
        int id = circle->getId();

        Group* group = root.findGroupById(groupId);

        if (group != nullptr) {
            group->add(circle);
        }

        return id;
    }

    int addRectangle(int x, int y, int width, int height, int groupId) {
        auto rectangle = std::make_shared<Rectangle>(x, y, width, height);
        int id = rectangle->getId();

        Group* group = root.findGroupById(groupId);

        if (group != nullptr) {
            group->add(rectangle);
        }

        return id;
    }

    int addGroup(int x, int y, int groupId) {
        auto groupElement = std::make_shared<Group>(x, y);
        int id = groupElement->getId();

        Group* group = root.findGroupById(groupId);

        if (group != nullptr) {
            group->add(groupElement);
        }

        return id;
    }

    void deleteElement(int id) {
        root.removeById(id);
    }

    void moveElement(int id, int x, int y) {
        auto command = std::make_shared<MoveCommand>(id, x, y);

        command->execute(root);
        undoStack.push_back(command);
        redoStack.clear();
    }

    void copyElement(int id, int targetGroupId) {
        GraphicElement* element = root.findById(id);
        Group* targetGroup = root.findGroupById(targetGroupId);

        if (element != nullptr && targetGroup != nullptr) {
            targetGroup->add(element->clone());
        }
    }

    void transferElement(int id, int targetGroupId) {
        auto element = root.removeById(id);
        Group* targetGroup = root.findGroupById(targetGroupId);

        if (element != nullptr && targetGroup != nullptr) {
            targetGroup->add(element);
        }
    }

    void undo() {
        if (undoStack.empty()) {
            std::cout << "Undo stack is empty." << std::endl;
            return;
        }

        auto command = undoStack.back();
        undoStack.pop_back();

        command->undo(root);
        redoStack.push_back(command);
    }

    void redo() {
        if (redoStack.empty()) {
            std::cout << "Redo stack is empty." << std::endl;
            return;
        }

        auto command = redoStack.back();
        redoStack.pop_back();

        command->execute(root);
        undoStack.push_back(command);
    }

    void findAt(int x, int y) {
        GraphicElement* found = root.findDeepestAt(x, y);

        if (found != nullptr) {
            std::cout << "Found: id=" << found->getId()
                      << " type=" << found->getName() << std::endl;
        } else {
            std::cout << "Element was not found." << std::endl;
        }
    }

    void printStructure() const {
        root.print();
    }

    void printAllElements() {
        std::vector<GraphicElement*> result;
        root.collect(result);

        std::cout << "Sequential traversal:" << std::endl;

        for (GraphicElement* element : result) {
            std::cout << "id=" << element->getId()
                      << " type=" << element->getName() << std::endl;
        }
    }
};

int main() {
    Editor editor;

    int rootId = editor.getRootId();

    int circle1 = editor.addCircle(10, 10, 5, rootId);
    int rectangle1 = editor.addRectangle(5, 7, 5, 6, rootId);

    int group1 = editor.addGroup(2, 2, rootId);
    editor.addRectangle(3, 4, 2, 3, group1);
    editor.addCircle(1, 5, 2, group1);

    int group2 = editor.addGroup(4, 6, group1);
    editor.addCircle(0, 1, 3, group2);

    std::cout << "Initial document:" << std::endl;
    editor.printStructure();

    std::cout << "\nSearch by coordinates:" << std::endl;
    editor.findAt(3, 7);

    std::cout << "\nMove circle:" << std::endl;
    editor.moveElement(circle1, 20, 20);
    editor.printStructure();

    std::cout << "\nUndo move:" << std::endl;
    editor.undo();
    editor.printStructure();

    std::cout << "\nRedo move:" << std::endl;
    editor.redo();
    editor.printStructure();

    std::cout << "\nCopy group:" << std::endl;
    editor.copyElement(group1, rootId);
    editor.printStructure();

    std::cout << "\nTransfer rectangle to group:" << std::endl;
    editor.transferElement(rectangle1, group1);
    editor.printStructure();

    std::cout << "\nDelete circle:" << std::endl;
    editor.deleteElement(circle1);
    editor.printStructure();

    std::cout << "\nIterator demonstration:" << std::endl;
    editor.printAllElements();

    return 0;
}