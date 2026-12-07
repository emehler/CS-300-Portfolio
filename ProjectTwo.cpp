//============================================================================
// Name        : ProjectTwo.cpp
// Author      : Eva Mehler
// Course      : CS 300 - Data Structures and Algorithms
// Description : ABCU Advising Assistance Program using a Binary Search Tree
//               to load, validate, sort, and display computer science courses
//               and their prerequisites from a CSV file.
//============================================================================

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

//============================================================================
// Data Structures
//============================================================================

// Holds information for a single course
struct Course {
    std::string courseNumber;
    std::string courseTitle;
    std::vector<std::string> prerequisites;
};

// Internal node structure for the Binary Search Tree
struct Node {
    Course course;
    Node* left;
    Node* right;

    explicit Node(const Course& courseData)
        : course(courseData), left(nullptr), right(nullptr) {
    }
};

// Binary Search Tree ordered alphanumerically by courseNumber
class CourseBST {
private:
    Node* root;

    // Recursively deletes all nodes in post-order to prevent memory leaks
    void destroySubtree(Node* node) {
        if (node == nullptr) {
            return;
        }
        destroySubtree(node->left);
        destroySubtree(node->right);
        delete node;
    }

    // Recursively inserts a course in alphanumeric order by courseNumber
    Node* insertNode(Node* node, const Course& course) {
        if (node == nullptr) {
            return new Node(course);
        }

        if (course.courseNumber < node->course.courseNumber) {
            node->left = insertNode(node->left, course);
        }
        else if (course.courseNumber > node->course.courseNumber) {
            node->right = insertNode(node->right, course);
        }
        else {
            // Update existing record if a duplicate course number is loaded
            node->course = course;
        }

        return node;
    }

    // Traverses the tree in-order (left, root, right) for alphanumeric output
    void printInOrder(const Node* node) const {
        if (node == nullptr) {
            return;
        }
        printInOrder(node->left);
        std::cout << node->course.courseNumber << ", "
            << node->course.courseTitle << "\n";
        printInOrder(node->right);
    }

public:
    CourseBST() : root(nullptr) {}

    ~CourseBST() {
        clear();
    }

    // Disable copying to prevent shallow-copy pointer issues
    CourseBST(const CourseBST&) = delete;
    CourseBST& operator=(const CourseBST&) = delete;

    // Frees all nodes and resets the tree (supports loading multiple files)
    void clear() {
        destroySubtree(root);
        root = nullptr;
    }

    bool isEmpty() const {
        return root == nullptr;
    }

    void insert(const Course& course) {
        root = insertNode(root, course);
    }

    // Prints all courses in ascending alphanumeric order
    void printCourseList() const {
        if (isEmpty()) {
            std::cout << "No course data loaded. Please load a data file first (Option 1).\n";
            return;
        }
        printInOrder(root);
    }

    // Searches the BST iteratively for a course number; returns nullptr if not found
    const Course* search(const std::string& courseNumber) const {
        const Node* current = root;

        while (current != nullptr) {
            if (courseNumber == current->course.courseNumber) {
                return &(current->course);
            }
            if (courseNumber < current->course.courseNumber) {
                current = current->left;
            }
            else {
                current = current->right;
            }
        }

        return nullptr;
    }
};

//============================================================================
// String & CSV Helper Functions
//============================================================================

// Removes leading and trailing whitespace (including Windows \r characters)
std::string trim(const std::string& text) {
    const std::string whitespace = " \t\r\n";
    const size_t start = text.find_first_not_of(whitespace);
    if (start == std::string::npos) {
        return "";
    }
    const size_t end = text.find_last_not_of(whitespace);
    return text.substr(start, end - start + 1);
}

// Converts a string to uppercase for case-insensitive course lookups
std::string toUpper(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
        [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
    return text;
}

// Splits a CSV line on commas and trims each field
std::vector<std::string> splitCSVLine(const std::string& line) {
    std::vector<std::string> tokens;
    std::stringstream ss(line);
    std::string token;

    while (std::getline(ss, token, ',')) {
        tokens.push_back(trim(token));
    }

    // Preserve a trailing empty token if the line ends with a comma
    if (!line.empty() && line.back() == ',') {
        tokens.push_back("");
    }

    return tokens;
}

// Removes optional surrounding quotes if the user pastes a quoted file path
std::string cleanFilePath(std::string path) {
    path = trim(path);
    if (path.size() >= 2 &&
        ((path.front() == '"' && path.back() == '"') ||
            (path.front() == '\'' && path.back() == '\''))) {
        path = path.substr(1, path.size() - 2);
    }
    return path;
}

//============================================================================
// File Loading & Validation (Two-Pass Approach)
//============================================================================

// Reads, validates, and loads course records from a CSV file into the BST.
// Pass 1 checks line structure and rejects embedded empty prerequisite fields.
// Pass 2 verifies every referenced prerequisite exists before inserting.
bool loadCoursesFromFile(const std::string& filePath, CourseBST& bst) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cout << "Error: Could not open file \"" << filePath << "\". "
            << "Please check the file name and path.\n";
        return false;
    }

    std::vector<Course> parsedCourses;
    std::unordered_set<std::string> validCourseNumbers;
    std::string line;
    int lineNumber = 0;
    int formatErrors = 0;

    // Pass 1: Parse lines and validate field structure
    while (std::getline(file, line)) {
        ++lineNumber;

        // Strip UTF-8 BOM if present on the first line
        if (lineNumber == 1 && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }

        // Skip completely blank lines
        if (trim(line).empty()) {
            continue;
        }

        std::vector<std::string> tokens = splitCSVLine(line);

        // Every valid line must contain at least a course number and title
        if (tokens.size() < 2 || tokens[0].empty() || tokens[1].empty()) {
            std::cout << "Format error on line " << lineNumber
                << ": Missing course number or course title. Line skipped.\n";
            ++formatErrors;
            continue;
        }

        // Strip trailing empty CSV padding columns (e.g., "MATH201,Discrete Mathematics,,")
        // while keeping embedded empty fields so they are caught as format errors
        while (tokens.size() > 2 && tokens.back().empty()) {
            tokens.pop_back();
        }

        Course course;
        course.courseNumber = toUpper(tokens[0]);
        course.courseTitle = tokens[1];

        bool hasEmptyPrereqError = false;
        for (size_t i = 2; i < tokens.size(); ++i) {
            if (tokens[i].empty()) {
                std::cout << "Format error on line " << lineNumber
                    << ": Empty prerequisite field detected for "
                    << course.courseNumber << ". Line skipped.\n";
                hasEmptyPrereqError = true;
                ++formatErrors;
                break;
            }
            course.prerequisites.push_back(toUpper(tokens[i]));
        }

        if (hasEmptyPrereqError) {
            continue;
        }

        validCourseNumbers.insert(course.courseNumber);
        parsedCourses.push_back(course);
    }

    file.close();

    if (parsedCourses.empty()) {
        std::cout << "Error: No valid course records were found in \"" << filePath << "\".\n";
        return false;
    }

    // Pass 2: Validate prerequisite references and populate the BST
    bst.clear();
    int loadedCount = 0;

    for (const Course& course : parsedCourses) {
        bool allPrereqsValid = true;

        for (const std::string& prereq : course.prerequisites) {
            if (validCourseNumbers.find(prereq) == validCourseNumbers.end()) {
                std::cout << "Validation error: Prerequisite " << prereq
                    << " for course " << course.courseNumber
                    << " does not exist in the file. Course skipped.\n";
                allPrereqsValid = false;
                break;
            }
        }

        if (allPrereqsValid) {
            bst.insert(course);
            ++loadedCount;
        }
    }

    std::cout << loadedCount << " courses loaded successfully";
    if (formatErrors > 0) {
        std::cout << " (" << formatErrors << " malformed line(s) skipped)";
    }
    std::cout << ".\n";

    return loadedCount > 0;
}

//============================================================================
// Course Display & Menu Functions
//============================================================================

// Looks up a course and displays its title and prerequisite numbers/titles
void printCourseInformation(const CourseBST& bst) {
    if (bst.isEmpty()) {
        std::cout << "No course data loaded. Please load a data file first (Option 1).\n";
        return;
    }

    std::cout << "What course do you want to know about? ";
    std::string input;
    std::getline(std::cin, input);

    const std::string courseNumber = toUpper(trim(input));
    if (courseNumber.empty()) {
        std::cout << "Invalid input. Please enter a valid course number.\n";
        return;
    }

    const Course* course = bst.search(courseNumber);
    if (course == nullptr) {
        std::cout << "Course " << courseNumber << " was not found.\n";
        return;
    }

    std::cout << course->courseNumber << ", " << course->courseTitle << "\n";

    if (course->prerequisites.empty()) {
        std::cout << "Prerequisites: None\n";
    }
    else {
        std::cout << "Prerequisites: ";
        for (size_t i = 0; i < course->prerequisites.size(); ++i) {
            const std::string& prereqNum = course->prerequisites[i];
            const Course* prereqCourse = bst.search(prereqNum);

            if (prereqCourse != nullptr) {
                std::cout << prereqCourse->courseNumber << " ("
                    << prereqCourse->courseTitle << ")";
            }
            else {
                std::cout << prereqNum;
            }

            if (i + 1 < course->prerequisites.size()) {
                std::cout << ", ";
            }
        }
        std::cout << "\n";
    }
}

// Displays the main menu matching the ABCU sample output
void displayMenu() {
    std::cout << "\n"
        << "1. Load Data Structure.\n"
        << "2. Print Course List.\n"
        << "3. Print Course.\n"
        << "9. Exit\n\n"
        << "What would you like to do? ";
}

//============================================================================
// Main Entry Point
//============================================================================

int main() {
    CourseBST courseTree;
    std::string choiceInput;

    std::cout << "Welcome to the course planner.\n";

    while (true) {
        displayMenu();

        // Read as a string so non-numeric input never breaks std::cin
        if (!std::getline(std::cin, choiceInput)) {
            break;
        }

        const std::string choice = trim(choiceInput);

        if (choice == "1") {
            std::cout << "Enter the course data file name: ";
            std::string filePath;
            std::getline(std::cin, filePath);
            filePath = cleanFilePath(filePath);

            if (filePath.empty()) {
                std::cout << "Error: File name cannot be empty.\n";
            }
            else {
                loadCoursesFromFile(filePath, courseTree);
            }
        }
        else if (choice == "2") {
            if (courseTree.isEmpty()) {
                std::cout << "No course data loaded. Please load a data file first (Option 1).\n";
            }
            else {
                std::cout << "Here is a sample schedule:\n\n";
                courseTree.printCourseList();
            }
        }
        else if (choice == "3") {
            printCourseInformation(courseTree);
        }
        else if (choice == "9") {
            std::cout << "Thank you for using the course planner!\n";
            break;
        }
        else {
            std::cout << choice << " is not a valid option.\n";
        }
    }

    return 0;
}