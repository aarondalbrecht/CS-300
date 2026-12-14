/*
Name: Aaron Albrecht
Description: This program assists ABCU academic advisors
by loading course information from a csv file into a binary
search tree.  Users can display an alphanumeric list of
courses or search for individual courses and their
prerequisites.
*/

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace std;

//Stores the information for an individual course
struct Course {
	string courseNumber;
	string title;
	vector<string> prerequisites;
};

//represents a node in the binary search tree
//smart pointers automatically manage child node memory
struct Node {
	Course course;
	unique_ptr<Node> left;
	unique_ptr<Node> right;

	explicit Node(const Course& value)
		: course(value) {}
};

//stores courses in a binary search tree ordered by course number
class BinarySearchTree {
private:
	unique_ptr<Node> root;

	//recursively insert a course into its appropriate position
	//smaller course numbers go left and larger numbers go right
	static void insert(unique_ptr<Node>& node, const Course& course) {
		if (!node) {
			node.reset(new Node(course));
		}
		else if (course.courseNumber < node->course.courseNumber) {
			insert(node->left, course);
		}
		else if (course.courseNumber > node->course.courseNumber) {
			insert(node->right, course);
		}
	}

	//visit the left subtree, current node, and right subtree
	//this displays courses in ascending order without additional sorting
	static void printAllCourses(const Node* node) {
		if (!node) return;
		printAllCourses(node->left.get());
		cout << node->course.courseNumber << ", " << node->course.title << '\n';
		printAllCourses(node->right.get());
	}

public:
	//begin recursive insertion at the root node
	void insert(const Course& course) { insert(root, course); }

	//begin in-order traversal at the root node
	void printAllCourses() const { printAllCourses(root.get()); }

	//search the tree by comparing course numbers
	//return nullptr if the requested course does not exist
	const Course* findCourse(const string& courseNumber) const {
		const Node* current = root.get();
		while (current) {
			if (courseNumber == current->course.courseNumber) {
				return &current->course;
			}
			//move left or right based on the requested course number
			current = courseNumber < current->course.courseNumber
				? current->left.get() : current->right.get();
		}
		return nullptr;
	}
};

//remove leading and trailing whitespace from input fields
string trim(const string& value) {
	const auto first = value.find_first_not_of(" \t\r\n");
	if (first == string::npos) return "";
	return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}

//converts all chars to uppercase for better comparison
string uppercase(string value) {
	transform(value.begin(), value.end(), value.begin(),
		[](unsigned char character) {
			return static_cast<char>(toupper(character));
		});
	return value;
}

//split a CSV line into individual fields
//preserve empty fields so missing required values can be detected
vector<string> splitLine(const string& line) {
	vector<string> tokens;
	size_t start = 0;
	while (true) {
		size_t end = line.find(',', start);
		tokens.push_back(trim(line.substr(start, end == string::npos ? end : end - start)));
		if (end == string::npos) break;
		start = end + 1;
	}
	return tokens;
}

//read and validate course data before loading it into the tree
//existing course data is preserved if validation fails
bool loadCourses(const string& filename, BinarySearchTree& courses) {
	ifstream file(filename);
	if (!file) {
		cout << "Error: Unable to open course file: " << filename << '\n';
		return false;
	}

	//temporarily store parsed rows until the entire file is validated
	vector<vector<string>> parsedRows;
	
	//track course numbers to detect duplicates and validate prerequisites
	set<string> courseNumbers;
	string line;
	size_t lineNumber = 0;

	//first pass: validate required fields and collect all course numbers
	while (getline(file, line)) {
		++lineNumber;
		if (trim(line).empty()) continue;
		vector<string> tokens = splitLine(line);
		//remove unused trailing prerequisite fields from the CSV file
		while (tokens.size() > 2 && tokens.back().empty()) tokens.pop_back();
		//ensure each course has a number and title with no missing fields
		if (tokens.size() < 2 || any_of(tokens.begin(), tokens.end(),
				[](const string& token) {return token.empty(); })) {
			cout << "Error: Invalid format on line " << lineNumber << '\n';
			return false;
		}
		//normalize course and prerequisite numbers for consistent comparisons
		tokens[0] = uppercase(tokens[0]);
		for (size_t i = 2; i < tokens.size(); ++i) tokens[i] = uppercase(tokens[i]);
		//reject duplicate course numbers before building the tree
		if (!courseNumbers.insert(tokens[0]).second) {
			cout << "Error: Duplicate course number: " << tokens[0] << '\n';
			return false;
		}
		parsedRows.push_back(move(tokens));
	}
	if (file.bad() || !file.eof()) {
		cout << "Error: Unable to read course file.\n";
		return false;
	}
	if (parsedRows.empty()) {
		cout << "Error: No courses found in file.\n";
		return false;
	}

	//second pass: verify that every prerequisite exists in the file
	//this allows prerequisites to appear after the courses requiring them
	for (const auto& tokens : parsedRows) {
		for (size_t i = 2; i < tokens.size(); ++i) {
			if (courseNumbers.count(tokens[i]) == 0) {
				cout << "Error: Invalid prerequisite " << tokens[i]
					<< " for course " << tokens[0] << '\n';
				return false;
			}
		}
	}

	//build a temporary tree using the validated course records
	BinarySearchTree newTree;
	for (const auto& tokens : parsedRows) {
		Course course;
		course.courseNumber = tokens[0];
		course.title = tokens[1];
		course.prerequisites.assign(tokens.begin() + 2, tokens.end());
		newTree.insert(course);
	}
	//replace the existing tree only after loading succeeds
	courses = move(newTree);
	return true;
}

//display the requested course and its prerequisite information
void searchCourse(const BinarySearchTree& courses, const string& courseNumber) {
	const Course* course = courses.findCourse(courseNumber);
	if (!course) {
		cout << "Course not found: " << courseNumber << '\n';
		return;
	}
	cout << course->courseNumber << ", " << course->title << '\n';
	cout << "Prerequisites:";
	if (course->prerequisites.empty()) {
		cout << " None\n";
	}
	else {
		cout << '\n';
		//look up each prerequisite to retrieve its course number and title
		for (const string& number : course->prerequisites) {
			const Course* prerequisite = courses.findCourse(number);
			if (prerequisite) {
				cout << prerequisite->courseNumber << ", " << prerequisite->title << '\n';
			}
		}
	}
}

int main() {
	BinarySearchTree courses;
	bool isLoaded = false;
	bool running = true;
	string choice;

	cout << "Welcome to the course planner.\n";

	//continue displaying the menu until the user chooses to exit
	while (running) {
		cout << "\n1. Load Data Structure.\n"
			<< "2. Print Course List.\n"
			<< "3. Print Course.\n"
			<< "9. Exit\n\n"
			<< "What would you like to do? ";

		//read the entire input to handle invalid menu selections
		if (!getline(cin, choice)) {
			break;
		}
		choice = trim(choice);

		//convert single-character input for use in the switch
		char menuChoice = choice.size() == 1 ? choice[0] : '\0';

		switch (menuChoice) {
		case '1': {
			//load course information from a user-specified file
			string filename;
			cout << "Enter the file name to load: ";
			if (!getline(cin, filename)) {
				running = false;
				break;

			}
			//preserve previously loaded data if loading fails
			if (loadCourses(trim(filename), courses)) {
				isLoaded = true;
				cout << "Courses loaded successfully.\n";
			}
			break;
		}
		case '2':
			//display the sorted course list if data has been loaded
			if (!isLoaded) {
				cout << "Error: Please load the course data first (Option 1).\n";
			}
			else {
				cout << "Here is a sample schedule:\n\n";
				courses.printAllCourses();
			}
			break;
		case '3': {
			//prevent course searches until data has been loaded
			if (!isLoaded) {
				cout << "Error: Please load the course data first (Option 1).\n";
				break;
			}
			string courseNumber;
			cout << "What course do you want to know about? ";
			if (!getline(cin, courseNumber)) {
				running = false;
				break;
			}
			//normalize and validate the requested course number
			courseNumber = uppercase(trim(courseNumber));
			if (courseNumber.empty()) {
				cout << "Please enter a valid course number.\n";
			}
			else {
				searchCourse(courses, courseNumber);
			}
			break;
		}
		case '9':
			//end the menu loop
			running = false;
			break;
		default:
			//handle unsupported menu selections
			if (choice.empty()) {
				cout << "Please enter a valid menu option.\n";
			}
			else {
				cout << choice << " is not a valid option.\n";
			}
			break;
		}
	}
	cout << "Thank you for using the course planner!\n";
	return 0;
}