#include "systemcomponents.h"

void LMSys::windowSizeCallback(GLFWwindow* window, int width, int height) { glViewport(0, 0, width, height); }

class LMSys::Book {
public:
	struct BorrowAccount {
		std::string name;
		Book* book;
		int borrowTime;
		bool returned = false;
	};
private:
	unsigned int bookID;
	std::string title;
	std::string author;
	unsigned int currQuantity;
	std::vector<BorrowAccount> borrows;

	int checkPunctuality(BorrowAccount) {

	}
public:

	Book(const std::string title, const std::string author, const unsigned int quantity) {
		this->bookID = LMSys::stock.size();
		this->title = title;
		this->author = author;
		this->currQuantity = quantity;

		borrows.clear();
		LMSys::stock.push_back(this);
	}
	int borrow(const std::string borrowerName) {
		if (currQuantity < 1) return -1;

		int currTime = time(NULL);

		BorrowAccount acc;
		acc.book = this;
		acc.borrowTime = currTime;
		acc.name = borrowerName;

		borrows.push_back(acc);

		currQuantity -= 1;
		return currTime;
	}
	bool returnBook(const std::string borrowerName, const int borrowToken) {
		for (const auto& acc : borrows) {
			if (acc.name == borrowerName && acc.borrowTime == borrowToken) {
				checkPunctuality(acc);
			}
		}
	}

	std::string getTitle() { return this->title; }
	std::string getAuthor() { return this->author; }
	std::vector<BorrowAccount> getBorrowHistory() { return borrows; }
};

//Helper variables and attributes for user-interface code
bool page_newCustomer;
bool page_bookReturn;
bool page_newBook;
bool page_borrowCheck, subPage_CheckByBook, subPage_checkByCustomer;
bool buf_bookNotSelected = false;
int buf_selectedBook = -1;
std::string buf_textMemory;
std::string buf_text2;
int timeBorrowed;
void clearState(bool* except);	//Helper function: clears all booleans and data buffers except the one in "except"

void LMSys::mainInterface() {
	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar;
	ImGui::Begin("LM LibSys Interface", NULL, windowFlags);

	///
	//** Content of the window **
	///
	ImGui::SeparatorText("Customer Options");
	//Specify a new book borrow, requiring the name of borrower
	if (ImGui::Button("New Borrow")) { clearState(&page_newCustomer); }
	if (page_newCustomer) {
		ImGui::BeginChild("borrower info");
		
		//Book selection interface (shows buttons with book name that can be clicked to set the selectedBook boolean)
		for (int i = 0; i < LMSys::stock.size(); i++) {
			bool called = false;
			if (i == buf_selectedBook) {
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.1f, 1.0f, 0.1f, 1.0f));
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.1f, 1.0f, 0.1f, 0.7f));
				called = true;
			}
			std::string buttonText = std::to_string(i) + ": " + LMSys::stock[i]->getTitle() + " (" + LMSys::stock[i]->getAuthor() + ')';
			if (ImGui::Button(buttonText.c_str())) buf_selectedBook = i;
			if(i < LMSys::stock.size() - 1) ImGui::SameLine();
			if (called) ImGui::PopStyleColor(2);
		}

		ImGui::InputText("Borrower Name", &buf_textMemory);
		if (ImGui::Button("Done")) {
			if (buf_selectedBook != -1) {
				timeBorrowed = LMSys::stock[buf_selectedBook]->borrow(buf_textMemory);
				buf_bookNotSelected = false;
			}
			else buf_bookNotSelected = true;
		}

		if (buf_selectedBook == -1 && buf_bookNotSelected) {
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.4f, 0.0f, 1.0f));
			ImGui::Text("Please select a book from the above first.");
			ImGui::PopStyleColor(1);
			if (ImGui::Button("Clear Message")) buf_bookNotSelected = false;
		}
		if (timeBorrowed == -1) {
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.4f, 0.0f, 1.0f));
			ImGui::Text("Unfortunately, the requested book is out of stock. Borrow Process failed.");
			ImGui::PopStyleColor(1);
			if (ImGui::Button("Clear Message")) timeBorrowed = 0;
		}

		ImGui::EndChild();
	}

	if (ImGui::Button("Book Return")) { clearState(&page_bookReturn); }
	if (page_bookReturn) {
		ImGui::BeginChild("borrower info");

		ImGui::EndChild();
	}

	ImGui::SeparatorText("Administrator Options");
	//Adding new book to library, with a book title and an author
	if (ImGui::Button("Add Book to Library")) { clearState(&page_newBook); }
	if (page_newBook) {
		ImGui::InputText("Book Title", &buf_textMemory);
		ImGui::InputText("Author", &buf_text2);

		Book *book = nullptr;
		if (ImGui::Button("Add")) book = new Book(buf_textMemory, buf_text2, 1);
	}
	//Checking the borrow history
	if (ImGui::Button("Check Borrow History")) { clearState(&page_borrowCheck); }
	if (page_borrowCheck) {
		if (ImGui::CollapsingHeader("Check by Book Title")) {
			//Book selection interface (shows buttons with book name that can be clicked to set the selectedBook boolean)
			for (int i = 0; i < LMSys::stock.size(); i++) {
				bool called = false;
				if (i == buf_selectedBook) {
					ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.1f, 1.0f, 0.1f, 1.0f));
					ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.1f, 1.0f, 0.1f, 0.7f));
					called = true;
				}

				std::string buttonText = std::to_string(i) + ": " + LMSys::stock[i]->getTitle() + " (" + LMSys::stock[i]->getAuthor() + ')';
				if (ImGui::Button(buttonText.c_str())) buf_selectedBook = i;
				if (i < LMSys::stock.size() - 1) ImGui::SameLine();
				if (called) ImGui::PopStyleColor(2);
			}

			if (buf_selectedBook != -1) {
				Book* ref = LMSys::stock.at(buf_selectedBook);
				std::vector<LMSys::Book::BorrowAccount> history = ref->getBorrowHistory();

				for (int i = 0; i < history.size(); i++) {
					if (ImGui::TreeNode(history[i].name.c_str())) {
						std::string borrowToken = std::to_string(history[i].borrowTime);
						std::string borrowTime = std::to_string((float)(time(NULL) - history[i].borrowTime) / 86400.0f);

						ImGui::Text(("Name: " + history[i].name).c_str());
						ImGui::Text(("Borrow time: " + borrowTime + " days ago.").c_str());
						ImGui::Text(("Borrow token: " + borrowToken).c_str());

						ImGui::TreePop();
					}
				}
			}
		}
		if (ImGui::CollapsingHeader("Check by Borrower Name")) {
			for (int i = 0; i < LMSys::stock.size(); i++) {
				Book* ref = LMSys::stock.at(i);
				std::vector<LMSys::Book::BorrowAccount> history = ref->getBorrowHistory();
				std::string nodeText = history[i].name + ": " + std::to_string(i) + " - " + ref->getTitle() + " (" + ref->getAuthor() + ')';

				for (int i = 0; i < history.size(); i++) {
					if (ImGui::TreeNode(nodeText.c_str())) {
						std::string borrowToken = std::to_string(history[i].borrowTime);
						std::string borrowTime = std::to_string((float)(time(NULL) - history[i].borrowTime) / 86400.0f);

						ImGui::Text(("Name: " + history[i].name).c_str());
						ImGui::Text(("Borrow time: " + borrowTime + " days ago.").c_str());
						ImGui::Text(("Borrow token: " + borrowToken).c_str());

						ImGui::TreePop();
					}
				}
			}
		}
	}

	///
	//** Window content ends here **
	///
	ImGui::End();
}
void clearState(bool* except) {
	bool currState = *except;
	//clear the boolean checking for open pages
	page_newCustomer = false;
	page_bookReturn = false;
	page_newBook = false;
	page_borrowCheck = false;
	*except = !currState;

	//clear buffer data
	buf_textMemory.clear();
	buf_text2.clear();
	buf_selectedBook = -1;
}