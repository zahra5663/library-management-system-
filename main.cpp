#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <ctime>
#include <algorithm>
using namespace std;

// lnked lists:
struct Book {
    string title;
    string author;
    string ISBN;
    bool available;
    Book* next;
};

struct User {
    int id;
    string name;
    string contact;
    string password;
    User* next;
};

struct Transaction {
    string ISBN;
    int userID;
    string action;
    string time;
    Transaction* next;
};

struct StackNode {
    string ISBN;
    int userID;
    string action;
    StackNode* next;
};

struct QueueNode {
    int userID;
    string ISBN;
    QueueNode* next;
};

// Global Pointers 
Book* bookHead = NULL;
User* userHead = NULL;
Transaction* transactionHead = NULL;
StackNode* undoStack = NULL;
QueueNode* borrowQueueFront = NULL;
QueueNode* borrowQueueRear = NULL;

string currentTime() {
    time_t now = time(0);
    tm* ltm = localtime(&now);
    char buffer[20];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", ltm);
    return string(buffer);
}

string toLower(string s) {
    transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

string trim(string s) {
    size_t start = s.find_first_not_of(" \t");
    size_t end = s.find_last_not_of(" \t");
    if (start == string::npos || end == string::npos) return "";
    return s.substr(start, end - start + 1);
}

void loadBooks() {
    ifstream file("books.csv");
    if (!file.is_open()) return;
    string line;
    while (getline(file,line)) {
        stringstream ss(line);
        string title, author, isbn, avail;
        getline(ss,title,','); getline(ss,author,','); getline(ss,isbn,','); getline(ss,avail,',');
        Book* newBook = new Book{title, author, isbn, (avail=="1"), NULL};
        if (!bookHead) bookHead = newBook;
        else { Book* temp = bookHead; while(temp->next) temp=temp->next; temp->next=newBook; }
    }
    file.close();
}

void saveBooks() {
    ofstream file("books.csv");
    Book* temp = bookHead;
    while (temp) {
        file << temp->title << "," << temp->author << "," << temp->ISBN << "," << (temp->available?1:0) << "\n";
        temp=temp->next;
    }
    file.close();
}

void loadUsers() {
    ifstream file("users.csv");
    if (!file.is_open()) return;
    string line;
    while(getline(file,line)) {
        stringstream ss(line);
        string id,name,contact,password;
        getline(ss,id,','); getline(ss,name,','); getline(ss,contact,','); getline(ss,password,',');
        User* newUser = new User{stoi(id),name,contact,password,NULL};
        if(!userHead) userHead=newUser;
        else { User* temp=userHead; while(temp->next) temp=temp->next; temp->next=newUser; }
    }
    file.close();
}

void saveUsers() {
    ofstream file("users.csv");
    User* temp=userHead;
    while(temp) {
        file << temp->id << "," << temp->name << "," << temp->contact << "," << temp->password << "\n";
        temp=temp->next;
    }
    file.close();
}

void loadTransactions() {
    ifstream file("transactions.csv");
    if (!file.is_open()) return;
    string line;
    while(getline(file,line)) {
        stringstream ss(line);
        string isbn,userID,action,time;
        getline(ss,isbn,','); getline(ss,userID,','); getline(ss,action,','); getline(ss,time,',');
        Transaction* newTran=new Transaction{isbn,stoi(userID),action,time,NULL};
        if(!transactionHead) transactionHead=newTran;
        else { Transaction* temp=transactionHead; while(temp->next) temp=temp->next; temp->next=newTran; }
    }
    file.close();
}


void addBook(string title, string author, string ISBN) {
    Book* newBook = new Book{trim(title), trim(author), trim(ISBN), true, NULL};
    if (!bookHead) bookHead = newBook;
    else { Book* temp = bookHead; while (temp->next) temp = temp->next; temp->next = newBook; }
    saveBooks();
    cout << "Book added successfully and saved to Excel (CSV)!\n";
}


void addUser(int id, string name, string contact, string password) {
    User* newUser = new User{id, trim(name), trim(contact), trim(password), NULL};
    if (!userHead) userHead = newUser;
    else { User* temp = userHead; while (temp->next) temp = temp->next; temp->next = newUser; }
    saveUsers();
    cout << "User added successfully and saved to Excel (CSV)!\n";
}

User* searchUserByID(int id) {
    for(User* u=userHead; u; u=u->next) if(u->id==id) return u;
    return nullptr;
}

Book* searchBookByTitle(string title) {
    for(Book* b=bookHead; b; b=b->next) if(toLower(b->title)==toLower(title)) return b;
    return nullptr;
}

void addTransaction(string ISBN, int userID, string action) {
    string timeStamp = currentTime();
    Transaction* newTran = new Transaction{trim(ISBN), userID, action, timeStamp, NULL};
    
    if (!transactionHead) transactionHead = newTran;
    else { Transaction* temp = transactionHead; while (temp->next) temp = temp->next; temp->next = newTran; }

    StackNode* newStack = new StackNode{trim(ISBN), userID, action, undoStack};
    undoStack = newStack;

    ofstream file("transactions.csv", ios::app);
    file << ISBN << "," << userID << "," << action << "," << timeStamp << "\n";
    file.close();
}

void borrowBook(int userID, string title) {
    User* user = searchUserByID(userID);
    Book* book = searchBookByTitle(title);
    if(!user) { cout<<"User not found!\n"; return; }
    if(!book) { cout<<"Book not found!\n"; return; }
    if(!book->available) { cout<<"Book already borrowed.\n"; return; }

    book->available=false;
    addTransaction(book->ISBN,userID,"borrowed");
    saveBooks();
    cout<<"Book borrowed successfully and updated in Excel!\n";
}

void returnBook(int userID, string title) {
    User* user = searchUserByID(userID);
    Book* book = searchBookByTitle(title);
    if(!user||!book) { cout<<"Invalid user or book!\n"; return; }
    if(book->available) { cout<<"Book was not borrowed!\n"; return; }

    book->available=true;
    addTransaction(book->ISBN,userID,"returned");
    saveBooks();
    cout<<"Book returned successfully and updated in Excel!\n";
}

void displayBooks() {
    if(!bookHead) { cout<<"No books available!\n"; return; }
    cout<<"\n--- Books ---\n";
    for(Book* b=bookHead; b; b=b->next)
        cout<<"Title: "<<b->title<<", Author: "<<b->author<<", ISBN: "<<b->ISBN
            <<", Available: "<<(b->available?"Yes":"No")<<"\n";
}

void displayTransactions(int userID=-1) {
    if(!transactionHead) { cout<<"No transactions!\n"; return; }
    cout<<"\n--- Transactions ---\n";
    for(Transaction* t=transactionHead; t; t=t->next)
        if(userID==-1 || t->userID==userID)
            cout<<"UserID: "<<t->userID<<", ISBN: "<<t->ISBN
                <<", Action: "<<t->action<<", Time: "<<t->time<<"\n";
}

const string ADMIN_PASSWORD="admin123";

void adminMenu() {
    while(true) {
        cout << "\n-----------------------------\n";
        cout << "          ADMIN MENU         \n";
        cout << "-----------------------------\n";
        cout<<"\n1.Add Book\n2.Add User\n3.View Books\n4.View Transactions\n5.Undo Last Transaction\n0.Logout\nChoice: ";
        int c; cin>>c; cin.ignore();
        if(c==0) break;
        if(c==1) { string t,a,isbn; cout<<"Title: "; getline(cin,t); cout<<"Author: "; getline(cin,a); cout<<"ISBN: "; getline(cin,isbn); addBook(t,a,isbn);}
        else if(c==2) { int id; string n,cnt,p; cout<<"UserID: "; cin>>id; cin.ignore(); cout<<"Name: "; getline(cin,n); cout<<"Contact: "; getline(cin,cnt); cout<<"Password: "; getline(cin,p); addUser(id,n,cnt,p);}
        else if(c==3) displayBooks();
        else if(c==4) displayTransactions();
        else if(c==5) cout<<"Undo feature coming soon!\n";
        else cout<<"Invalid choice!\n";
    }
}

void userMenu(User* u) {
    while(true) {
         cout << "\n-----------------------------\n";
        cout << "         USER MENU           \n";
        cout << "-----------------------------\n";
        cout<<"\n1.View Books\n2.Borrow Book\n3.Return Book\n4.My Transactions\n0.Logout\nChoice: ";
        int c; cin>>c; cin.ignore();
        if(c==0) break;
        if(c==1) displayBooks();
        else if(c==2) { string t; cout<<"Book Title: "; getline(cin,t); borrowBook(u->id,t); }
        else if(c==3) { string t; cout<<"Book Title: "; getline(cin,t); returnBook(u->id,t); }
        else if(c==4) displayTransactions(u->id);
        else cout<<"Invalid choice!\n";
    }
}

int main() {
    loadBooks();
    loadUsers();
    loadTransactions();

    while(true) {
        cout << "\n==============================\n";
    cout << "      LIBRARY MANAGEMENT       \n";
    cout << "==============================\n";
    cout << "1. Admin Login\n2. User Login\n3. Exit\n";
    cout << "Choice: ";
        int c; cin>>c; cin.ignore();
        if(c==3) break;
        if(c==1) { string pass; cout<<"Enter Admin Password: "; getline(cin,pass); if(pass==ADMIN_PASSWORD) adminMenu(); else cout<<"Wrong Password!\n";}
        else if(c==2) { int id; string pass; cout<<"UserID: "; cin>>id; cin.ignore(); cout<<"Password: "; getline(cin,pass); User* u=searchUserByID(id); if(u && u->password==pass) userMenu(u); else cout<<"Login Failed!\n"; }
        else cout<<"Invalid Choice!\n";
    }

    cout<<"Goodbye!\n";
}
