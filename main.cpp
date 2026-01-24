/*
 * Netflix Inventory Management System
 * Author: Shivansh_m
 * Description: OOPS-based content rental client with persistence and Docker support.
 */

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <memory>

using namespace std;

// --- Helper Functions for Date ---
string getCurrentDate() {
    time_t now = time(0);
    tm *ltm = localtime(&now);
    stringstream ss;
    ss << 1900 + ltm->tm_year << "-" << 1 + ltm->tm_mon << "-" << ltm->tm_mday;
    return ss.str();
}

string getReturnDate(int daysAdded) {
    time_t now = time(0) + (daysAdded * 24 * 60 * 60);
    tm *ltm = localtime(&now);
    stringstream ss;
    ss << 1900 + ltm->tm_year << "-" << 1 + ltm->tm_mon << "-" << ltm->tm_mday;
    return ss.str();
}

// --- Base Class: Content ---
class Content {
protected:
    int id;
    string title;
    string genre;
    double rating;
    bool is_rented;
    bool is_purchased; // For the specific user context or global inventory tracking

public:
    Content(int id, string t, string g, double r) 
        : id(id), title(t), genre(g), rating(r), is_rented(false), is_purchased(false) {}

    virtual ~Content() {}

    int getId() const { return id; }
    string getTitle() const { return title; }
    string getGenre() const { return genre; }
    double getRating() const { return rating; }
    
    // Pure virtual functions for polymorphism
    virtual void display() const = 0;
    virtual string getType() const = 0;
    virtual double getRentCost() const = 0;
    virtual double getPurchaseCost() const = 0;
    virtual string toFileString() const = 0; // Serialization
};

// --- Derived Class: Movie ---
class Movie : public Content {
    int duration; // in minutes
    double rentCost;
    double purchaseCost;

public:
    Movie(int id, string t, string g, double r, int d, double rc, double pc)
        : Content(id, t, g, r), duration(d), rentCost(rc), purchaseCost(pc) {}

    void display() const override {
        cout << "[Movie] ID: " << id << " | Title: " << title << " | Genre: " << genre 
             << " | Rating: " << rating << "/10\n"
             << "        Duration: " << duration << " mins | Rent: $" << rentCost 
             << " | Buy: $" << purchaseCost << endl;
    }

    string getType() const override { return "Movie"; }
    double getRentCost() const override { return rentCost; }
    double getPurchaseCost() const override { return purchaseCost; }

    string toFileString() const override {
        stringstream ss;
        ss << id << "," << title << "," << genre << "," << rating << "," 
           << duration << "," << rentCost << "," << purchaseCost;
        return ss.str();
    }
};

// --- Derived Class: TVShow ---
class TVShow : public Content {
    int seasons;
    int episodes;
    double rentCostPerSeason;
    double purchaseCostPerSeason;

public:
    TVShow(int id, string t, string g, double r, int s, int e, double rc, double pc)
        : Content(id, t, g, r), seasons(s), episodes(e), rentCostPerSeason(rc), purchaseCostPerSeason(pc) {}

    void display() const override {
        cout << "[TV Show] ID: " << id << " | Title: " << title << " | Genre: " << genre 
             << " | Rating: " << rating << "/10\n"
             << "          Seasons: " << seasons << " | Episodes: " << episodes 
             << " | Rent/S: $" << rentCostPerSeason << " | Buy/S: $" << purchaseCostPerSeason << endl;
    }

    string getType() const override { return "TVShow"; }
    double getRentCost() const override { return rentCostPerSeason * seasons; } // Simplification: Renting all seasons
    double getPurchaseCost() const override { return purchaseCostPerSeason * seasons; }

    string toFileString() const override {
        stringstream ss;
        ss << id << "," << title << "," << genre << "," << rating << "," 
           << seasons << "," << episodes << "," << rentCostPerSeason << "," << purchaseCostPerSeason;
        return ss.str();
    }
};

// --- Structure for Rented/Purchased Items ---
struct UserItem {
    int contentId;
    string title;
    string type; // "Rent" or "Buy"
    double cost;
    string dateAction;
    string dateReturn; // Only for rent
};

// --- Class: User ---
class User {
    string username;
    string password;
    bool isAdmin;
    vector<UserItem> history;

public:
    User(string u, string p, bool admin = false) : username(u), password(p), isAdmin(admin) {}

    string getUsername() const { return username; }
    bool checkPassword(string p) const { return password == p; }
    bool getIsAdmin() const { return isAdmin; }

    void addTransaction(UserItem item) {
        history.push_back(item);
    }

    void removeRental(int contentId) {
        for (auto it = history.begin(); it != history.end(); ++it) {
            if (it->contentId == contentId && it->type == "Rent") {
                history.erase(it);
                return;
            }
        }
    }

    double getTotalCharges() const {
        double total = 0;
        for (const auto& item : history) {
            total += item.cost;
        }
        return total;
    }

    void viewHistory() const {
        if (history.empty()) {
            cout << "No transaction history." << endl;
            return;
        }
        cout << "\n--- Account History for " << username << " ---\n";
        cout << left << setw(20) << "Title" << setw(10) << "Type" << setw(10) << "Cost" << setw(15) << "Date" << "Return By" << endl; 
        cout << "----------------------------------------------------------------" << endl;
        for (const auto& item : history) {
            cout << left << setw(20) << item.title 
                 << setw(10) << item.type 
                 << "$" << setw(9) << item.cost 
                 << setw(15) << item.dateAction;
            if (item.type == "Rent") cout << item.dateReturn;
            cout << endl;
        }
        cout << "Total Charges Due/Paid: $" << getTotalCharges() << endl;
    }

    // Serialization for User
    // Format: username,password,isAdmin,count | id,title,type,cost,date,return|...
    string toFileString() const {
        stringstream ss;
        ss << username << "," << password << "," << isAdmin << "," << history.size();
        for(const auto& item : history) {
            ss << "|" << item.contentId << "," << item.title << "," << item.type << "," 
               << item.cost << "," << item.dateAction << "," << item.dateReturn;
        }
        return ss.str();
    }

    void loadHistoryFromString(string histStr) {
        stringstream ss(histStr);
        string segment;
        while(getline(ss, segment, '|')) {
            if(segment.empty()) continue;
            stringstream vs(segment);
            string val, t_title, t_type, t_date, t_ret;
            int t_id;
            double t_cost;
            
            // Parsing inner csv
            getline(vs, val, ','); t_id = stoi(val);
            getline(vs, t_title, ',');
            getline(vs, t_type, ',');
            getline(vs, val, ','); t_cost = stod(val);
            getline(vs, t_date, ',');
            getline(vs, t_ret, ',');
            
            history.push_back({t_id, t_title, t_type, t_cost, t_date, t_ret});
        }
    }
};

// --- System Manager Class (Singleton-like approach in main) ---
class NetflixSystem {
    vector<Content*> library;
    vector<User> users;
    User* currentUser;

    int nextId = 1;

public:
    NetflixSystem() : currentUser(nullptr) {}

    ~NetflixSystem() {
        for (auto c : library) delete c;
    }

    // --- File Persistence ---
    void saveData() {
        ofstream mFile("movies.txt");
        ofstream tFile("tvshows.txt");
        ofstream uFile("users.txt");

        for (auto c : library) {
            if (c->getType() == "Movie") mFile << c->toFileString() << endl;
            else tFile << c->toFileString() << endl;
        }

        for (const auto& u : users) {
            uFile << u.toFileString() << endl;
        }
        cout << "System data saved." << endl;
    }

    void loadData() {
        // Load Movies
        ifstream mFile("movies.txt");
        string line;
        while (getline(mFile, line)) {
            stringstream ss(line);
            string val, t, g;
            int id, d;
            double r, rc, pc;
            
            getline(ss, val, ','); id = stoi(val);
            getline(ss, t, ',');
            getline(ss, g, ',');
            getline(ss, val, ','); r = stod(val);
            getline(ss, val, ','); d = stoi(val);
            getline(ss, val, ','); rc = stod(val);
            getline(ss, val, ','); pc = stod(val);

            library.push_back(new Movie(id, t, g, r, d, rc, pc));
            nextId = max(nextId, id + 1);
        }

        // Load TV Shows
        ifstream tFile("tvshows.txt");
        while (getline(tFile, line)) {
            stringstream ss(line);
            string val, t, g;
            int id, s, e;
            double r, rc, pc;

            getline(ss, val, ','); id = stoi(val);
            getline(ss, t, ',');
            getline(ss, g, ',');
            getline(ss, val, ','); r = stod(val);
            getline(ss, val, ','); s = stoi(val);
            getline(ss, val, ','); e = stoi(val);
            getline(ss, val, ','); rc = stod(val);
            getline(ss, val, ','); pc = stod(val);

            library.push_back(new TVShow(id, t, g, r, s, e, rc, pc));
            nextId = max(nextId, id + 1);
        }

        // Load Users
        ifstream uFile("users.txt");
        while (getline(uFile, line)) {
            // Split metadata and history
            size_t firstPipe = line.find('|');
            string meta = (firstPipe == string::npos) ? line : line.substr(0, firstPipe);
            string hist = (firstPipe == string::npos) ? "" : line.substr(firstPipe + 1);

            stringstream ss(meta);
            string u, p, val;
            bool admin;
            int histCount;

            getline(ss, u, ',');
            getline(ss, p, ',');
            getline(ss, val, ','); admin = stoi(val);
            getline(ss, val, ','); histCount = stoi(val);

            User newUser(u, p, admin);
            if (!hist.empty()) newUser.loadHistoryFromString(hist);
            users.push_back(newUser);
        }
        
        // Add default admin if no users exist
        if(users.empty()) {
            users.push_back(User("admin", "admin123", true));
        }
    }

    // --- Authentication ---
    void registerUser() {
        string u, p;
        cout << "Enter Username: "; cin >> u;
        for (const auto& user : users) {
            if (user.getUsername() == u) {
                cout << "Username already exists!\n";
                return;
            }
        }
        cout << "Enter Password: "; cin >> p;
        users.push_back(User(u, p, false));
        cout << "Registration successful!\n";
    }

    bool login() {
        string u, p;
        cout << "Enter Username: "; cin >> u;
        cout << "Enter Password: "; cin >> p;
        for (auto& user : users) {
            if (user.getUsername() == u && user.checkPassword(p)) {
                currentUser = &user;
                cout << "Login successful! Welcome " << u << ".\n";
                return true;
            }
        }
        cout << "Invalid credentials.\n";
        return false;
    }

    void logout() {
        currentUser = nullptr;
    }

    // --- Core Features ---
    void browseContent() {
        cout << "\n--- Catalog ---\n";
        for (const auto& c : library) {
            c->display();
            cout << "----------------" << endl;
        }
    }

    void searchContent() {
        string query;
        cout << "Enter Title or Genre to search: ";
        cin.ignore();
        getline(cin, query);
        
        cout << "\n--- Search Results ---\n";
        bool found = false;
        // Simple case-insensitive logic could be added here
        for (const auto& c : library) {
            if (c->getTitle().find(query) != string::npos || c->getGenre().find(query) != string::npos) {
                c->display();
                found = true;
            }
        }
        if (!found) cout << "No content found." << endl;
    }

    void rentOrBuy() {
        int id;
        cout << "Enter Content ID to Rent/Buy: "; cin >> id;
        
        Content* selected = nullptr;
        for(auto c : library) {
            if(c->getId() == id) {
                selected = c;
                break;
            }
        }

        if (!selected) {
            cout << "Invalid ID.\n";
            return;
        }

        int choice;
        cout << "1. Rent ($" << selected->getRentCost() << ")\n2. Buy ($" << selected->getPurchaseCost() << ")\nChoice: ";
        cin >> choice;

        UserItem item;
        item.contentId = selected->getId();
        item.title = selected->getTitle();
        item.dateAction = getCurrentDate();
        
        if (choice == 1) {
            item.type = "Rent";
            item.cost = selected->getRentCost();
            item.dateReturn = getReturnDate(7); // 7 day rental
            cout << "Rented! Please return by " << item.dateReturn << endl;
        } else if (choice == 2) {
            item.type = "Buy";
            item.cost = selected->getPurchaseCost();
            item.dateReturn = "N/A";
            cout << "Purchased! Added to collection.\n";
        } else {
            cout << "Invalid choice.\n";
            return;
        }
        
        currentUser->addTransaction(item);
    }

    void returnContent() {
        currentUser->viewHistory();
        int id;
        cout << "Enter Content ID to return (Only Rentals): "; cin >> id;
        currentUser->removeRental(id);
        cout << "If item existed in rentals, it has been returned.\n";
    }

    // --- Admin Features ---
    void adminAddContent() {
        if (!currentUser || !currentUser->getIsAdmin()) return;
        
        int typeChoice;
        cout << "Add: 1. Movie, 2. TV Show\nChoice: "; cin >> typeChoice;
        
        string t, g;
        double r, rc, pc;
        
        cout << "Title: "; cin.ignore(); getline(cin, t);
        cout << "Genre: "; getline(cin, g);
        cout << "Rating (0-10): "; cin >> r;

        if (typeChoice == 1) {
            int d;
            cout << "Duration (mins): "; cin >> d;
            cout << "Rent Cost: "; cin >> rc;
            cout << "Purchase Cost: "; cin >> pc;
            library.push_back(new Movie(nextId++, t, g, r, d, rc, pc));
        } else {
            int s, e;
            cout << "Seasons: "; cin >> s;
            cout << "Episodes/Season: "; cin >> e;
            cout << "Rent Cost/Season: "; cin >> rc;
            cout << "Purchase Cost/Season: "; cin >> pc;
            library.push_back(new TVShow(nextId++, t, g, r, s, e, rc, pc));
        }
        cout << "Content added successfully.\n";
    }

    void adminRemoveContent() {
        if (!currentUser || !currentUser->getIsAdmin()) return;
        int id;
        cout << "Enter Content ID to remove: "; cin >> id;
        
        auto it = remove_if(library.begin(), library.end(), [id](Content* c) {
            if (c->getId() == id) {
                delete c;
                return true;
            }
            return false;
        });

        if (it != library.end()) {
            library.erase(it, library.end());
            cout << "Content removed.\n";
        } else {
            cout << "ID not found.\n";
        }
    }

    void adminCheckUser() {
        if (!currentUser || !currentUser->getIsAdmin()) return;
        string uName;
        cout << "Enter Username to inspect: "; cin >> uName;
        
        for (const auto& user : users) {
            if (user.getUsername() == uName) {
                user.viewHistory();
                return;
            }
        }
        cout << "User not found.\n";
    }

    void run() {
        loadData();
        while (true) {
            if (!currentUser) {
                cout << "\n=== NETFLIX CLI ===\n1. Login\n2. Sign Up\n3. Exit\nChoice: ";
                int choice;
                if (!(cin >> choice)) { // Handle non-integer input
                     cin.clear(); cin.ignore(1000, '\n'); continue; 
                }

                if (choice == 1) {
                    if (login() && currentUser->getIsAdmin()) {
                        // Admin Menu Loop
                        while(currentUser) {
                            cout << "\n[ADMIN MENU]\n1. Add Content\n2. Remove Content\n3. Check User Charges\n4. Logout\nChoice: ";
                            int aChoice; cin >> aChoice;
                            switch(aChoice) {
                                case 1: adminAddContent(); break;
                                case 2: adminRemoveContent(); break;
                                case 3: adminCheckUser(); break;
                                case 4: logout(); break;
                                default: cout << "Invalid.\n";
                            }
                        }
                    }
                }
                else if (choice == 2) registerUser();
                else if (choice == 3) { saveData(); break; }
            } else {
                // Regular User Menu
                cout << "\n[USER MENU: " << currentUser->getUsername() << "]\n";
                cout << "1. Browse Content\n2. Search Content\n3. Rent/Buy\n4. Return Rental\n5. View My History/Charges\n6. Logout\nChoice: ";
                int uChoice; cin >> uChoice;
                switch (uChoice) {
                    case 1: browseContent(); break;
                    case 2: searchContent(); break;
                    case 3: rentOrBuy(); break;
                    case 4: returnContent(); break;
                    case 5: currentUser->viewHistory(); break;
                    case 6: logout(); break;
                    default: cout << "Invalid.\n";
                }
            }
        }
    }
};

int main() {
    NetflixSystem system;
    system.run();
    return 0;
}