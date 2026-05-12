#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <algorithm>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <memory>
#include <map>
#include <filesystem>
#include <functional>

using std::cin;
using std::cout;
using std::endl;
using std::string;
using std::vector;

class ReportVisitor;
class ITicketState;
class NewState;
class InProgressState;
class ResolvedState;
class RejectedState;

class User {
private:
    int id = 0;
    string phone;
    string fullName;
    string password;
    string role; // "User" or "Admin"

public:
    virtual ~User() {}

    int getId() const {
        return id;
    }

    void setId(int value) {
        id = value;
    }

    const string& getPhone() const {
        return phone;
    }

    void setPhone(const string& value) {
        phone = value;
    }

    const string& getFullName() const {
        return fullName;
    }

    void setFullName(const string& value) {
        fullName = value;
    }

    const string& getPassword() const {
        return password;
    }

    void setPassword(const string& value) {
        password = value;
    }

    const string& getRole() const {
        return role;
    }

    void setRole(const string& value) {
        role = value;
    }

    virtual bool isAdmin() const = 0;
    virtual void accept(ReportVisitor& visitor) const = 0;
};

class SimpleUser : public User {
public:
    SimpleUser() {
        setRole("User");
    }

    bool isAdmin() const override {
        return false;
    }

    void accept(ReportVisitor& visitor) const override;
};

class AdminUser : public User {
public:
    AdminUser() {
        setRole("Admin");
    }

    bool isAdmin() const override {
        return true;
    }

    void accept(ReportVisitor& visitor) const override;
};

class MainMenu {
public:
    virtual ~MainMenu() {}
    virtual void show() const = 0;
};

class TicketMenu {
public:
    virtual ~TicketMenu() {}
    virtual void show() const = 0;
};

class Ticket;
class TextDatabaseFacade;
class ITicketObserver;

static string getCurrentLocalDate();
static char readSingleCharChoice(const string& prompt);
static void clearScreen();
static void pause();

class IMenuComponent {
public:
    virtual ~IMenuComponent() {}
    virtual string getName() const = 0;
    virtual void execute() = 0;
};

class MenuAction : public IMenuComponent {
private:
    string name;
    std::function<void()> action;

public:
    MenuAction(const string& nameValue, std::function<void()> actionValue)
        : name(nameValue), action(actionValue) {}

    string getName() const override {
        return name;
    }

    void execute() override {
        action();
    }
};

class Menu : public IMenuComponent {
private:
    string name;
    vector<std::shared_ptr<IMenuComponent>> components;

public:
    explicit Menu(const string& nameValue) : name(nameValue) {}

    string getName() const override {
        return name;
    }

    void add(std::shared_ptr<IMenuComponent> component) {
        components.push_back(component);
    }

    void execute() override {
        while (true) {
            clearScreen();
            cout << "\n=== " << name << " ===\n";
            for (size_t i = 0; i < components.size(); i++) {
                cout << (i + 1) << ") " << components[i]->getName() << "\n";
            }
            cout << "0) Exit / Back\n";

            char c = readSingleCharChoice("Your choice: ");
            if (c == '0') break;
            if (c >= '1' && c <= static_cast<char>('0' + components.size())) {
                size_t index = static_cast<size_t>(c - '1');
                components[index]->execute();
                continue;
            }

            cout << "Invalid choice.\n";
            pause();
        }
    }
};

class Notification {
private:
    int userId = 0;
    int ticketId = 0;
    string message;
    string createdAt;

public:
    Notification() {}

    Notification(int userIdValue, int ticketIdValue, const string& messageValue, const string& createdAtValue)
        : userId(userIdValue), ticketId(ticketIdValue), message(messageValue), createdAt(createdAtValue) {}

    int getUserId() const {
        return userId;
    }

    void setUserId(int value) {
        userId = value;
    }

    int getTicketId() const {
        return ticketId;
    }

    void setTicketId(int value) {
        ticketId = value;
    }

    const string& getMessage() const {
        return message;
    }

    void setMessage(const string& value) {
        message = value;
    }

    const string& getCreatedAt() const {
        return createdAt;
    }

    void setCreatedAt(const string& value) {
        createdAt = value;
    }
};

class TicketCategory {
private:
    string name;
    string description;
    string department;

public:
    TicketCategory(const string& nameValue, const string& descriptionValue, const string& departmentValue)
        : name(nameValue), description(descriptionValue), department(departmentValue) {}

    const string& getName() const {
        return name;
    }

    const string& getDescription() const {
        return description;
    }

    const string& getDepartment() const {
        return department;
    }
};

class CategoryFactory {
private:
    std::map<string, std::shared_ptr<TicketCategory> > categoriesPool;

public:
    std::shared_ptr<TicketCategory> getCategory(const string& name) {
        string normalizedName = name;
        if (normalizedName.empty()) normalizedName = "default";

        std::map<string, std::shared_ptr<TicketCategory> >::iterator it = categoriesPool.find(normalizedName);
        if (it != categoriesPool.end()) {
            return it->second;
        }

        std::shared_ptr<TicketCategory> category(
            new TicketCategory(normalizedName, "General description", "General department")
        );
        categoriesPool[normalizedName] = category;
        return category;
    }

    std::shared_ptr<TicketCategory> upsertCategory(const string& name, const string& description, const string& department) {
        string normalizedName = name;
        if (normalizedName.empty()) normalizedName = "default";

        std::shared_ptr<TicketCategory> category(
            new TicketCategory(normalizedName, description, department)
        );
        categoriesPool[normalizedName] = category;
        return category;
    }

    void removeCategory(const string& name) {
        categoriesPool.erase(name);
    }
};

class ITicketPrinter {
public:
    virtual ~ITicketPrinter() {}
    virtual string print(const Ticket& ticket) const = 0;
};

class BasicTicketPrinter : public ITicketPrinter {
public:
    string print(const Ticket& ticket) const override;
};

class TicketPrinterDecorator : public ITicketPrinter {
protected:
    std::unique_ptr<ITicketPrinter> wrapped;

public:
    explicit TicketPrinterDecorator(std::unique_ptr<ITicketPrinter> printer)
        : wrapped(std::move(printer)) {}
};

class StatusDecorator : public TicketPrinterDecorator {
public:
    explicit StatusDecorator(std::unique_ptr<ITicketPrinter> printer)
        : TicketPrinterDecorator(std::move(printer)) {}

    string print(const Ticket& ticket) const override;
};

class MetadataDecorator : public TicketPrinterDecorator {
public:
    explicit MetadataDecorator(std::unique_ptr<ITicketPrinter> printer)
        : TicketPrinterDecorator(std::move(printer)) {}

    string print(const Ticket& ticket) const override;
};

class ResponseDecorator : public TicketPrinterDecorator {
public:
    explicit ResponseDecorator(std::unique_ptr<ITicketPrinter> printer)
        : TicketPrinterDecorator(std::move(printer)) {}

    string print(const Ticket& ticket) const override;
};

class UserMainMenu : public MainMenu {
public:
    void show() const override {
        cout << "\n=== User Menu ===\n";
        cout << "1) Create ticket/appeal\n";
        cout << "2) View my records\n";
        cout << "3) My data\n";
        cout << "4) Notifications\n";
        cout << "0) Logout\n";
    }
};

class AdminMainMenu : public MainMenu {
public:
    void show() const override {
        cout << "\n=== Administrator Menu ===\n";
        cout << "1) View all records\n";
        cout << "2) My data\n";
        cout << "3) Manage categories\n";
        cout << "4) Generate report\n";
        cout << "0) Logout\n";
    }
};

class UserTicketMenu : public TicketMenu {
public:
    void show() const override {
        cout << "\n1) Edit my record (only 'New')\n";
        cout << "2) Delete my record (only 'New')\n";
        cout << "3) Change my record category (only 'New')\n";
        cout << "0) Go back\n";
    }
};

class AdminTicketMenu : public TicketMenu {
public:
    void show() const override {
        cout << "\n1) Change record status\n";
        cout << "2) Add/change response\n";
        cout << "3) Delete record\n";
        cout << "4) Change record category\n";
        cout << "0) Go back\n";
    }
};

class UIFactory {
public:
    virtual ~UIFactory() {}
    virtual std::unique_ptr<MainMenu> createMainMenu() const = 0;
    virtual std::unique_ptr<TicketMenu> createTicketMenu() const = 0;
    virtual std::unique_ptr<ITicketPrinter> createTicketPrinter() const = 0;
};

class UserUIFactory : public UIFactory {
public:
    std::unique_ptr<MainMenu> createMainMenu() const override {
        return std::unique_ptr<MainMenu>(new UserMainMenu());
    }

    std::unique_ptr<TicketMenu> createTicketMenu() const override {
        return std::unique_ptr<TicketMenu>(new UserTicketMenu());
    }

    std::unique_ptr<ITicketPrinter> createTicketPrinter() const override {
        return std::unique_ptr<ITicketPrinter>(
            new ResponseDecorator(
                std::unique_ptr<ITicketPrinter>(
                    new StatusDecorator(
                        std::unique_ptr<ITicketPrinter>(new BasicTicketPrinter())
                    )
                )
            )
        );
    }
};

class AdminUIFactory : public UIFactory {
public:
    std::unique_ptr<MainMenu> createMainMenu() const override {
        return std::unique_ptr<MainMenu>(new AdminMainMenu());
    }

    std::unique_ptr<TicketMenu> createTicketMenu() const override {
        return std::unique_ptr<TicketMenu>(new AdminTicketMenu());
    }

    std::unique_ptr<ITicketPrinter> createTicketPrinter() const override {
        return std::unique_ptr<ITicketPrinter>(
            new MetadataDecorator(
                std::unique_ptr<ITicketPrinter>(
                    new ResponseDecorator(
                        std::unique_ptr<ITicketPrinter>(
                            new StatusDecorator(
                                std::unique_ptr<ITicketPrinter>(new BasicTicketPrinter())
                            )
                        )
                    )
                )
            )
        );
    }
};

typedef std::unique_ptr<User> UserPtr;
typedef vector<UserPtr> UserStorage;

// Factory Method for role-based user creation.
static UserPtr createUser(const string& role) {
    if (role == "Admin") {
        return UserPtr(new AdminUser());
    }
    return UserPtr(new SimpleUser());
}

static UserPtr createUser(const string& role, int id, const string& phone, const string& fullName, const string& password) {
    UserPtr user = createUser(role);
    user->setId(id);
    user->setPhone(phone);
    user->setFullName(fullName);
    user->setPassword(password);
    return user;
}

// Abstract Factory selection for role-specific console menus.
static std::unique_ptr<UIFactory> createUIFactory(const User& user) {
    if (user.isAdmin()) {
        return std::unique_ptr<UIFactory>(new AdminUIFactory());
    }
    return std::unique_ptr<UIFactory>(new UserUIFactory());
}

static void userMenu(UserStorage& users, vector<Ticket>& tickets, vector<string>& categories, vector<Notification>& notifications, CategoryFactory& categoryFactory, TextDatabaseFacade& database, User& currentUser, const string& usersPath, const UIFactory& uiFactory);
static void adminMenu(UserStorage& users, vector<Ticket>& tickets, vector<string>& categories, vector<Notification>& notifications, CategoryFactory& categoryFactory, TextDatabaseFacade& database, User& currentUser, const string& usersPath, const string& ticketsPath, const string& categoriesPath, const UIFactory& uiFactory);

class ITicketObserver {
public:
    virtual ~ITicketObserver() {}
    virtual void onTicketChanged(const Ticket& ticket, const string& action, const string& createdAt) = 0;
};

class ITicketState {
public:
    virtual ~ITicketState() {}
    virtual string getStatusName() const = 0;
    virtual bool editTicket(Ticket& ticket, const string& newText) = 0;
    virtual bool addResponse(Ticket& ticket, const string& response) = 0;
    virtual bool reject(Ticket& ticket) = 0;
};

class Ticket {
private:
    int id = 0;
    int ownerId = 0;
    string type;   // "ticket" or "appeal"
    std::unique_ptr<ITicketState> state;
    string name;
    std::shared_ptr<TicketCategory> category;
    string text;
    string response;
    string publishDate;
    vector<ITicketObserver*> observers;
    string pendingObserverAction;

public:
    Ticket() {}
    Ticket(const Ticket&) = delete;
    Ticket& operator=(const Ticket&) = delete;
    Ticket(Ticket&&) = default;
    Ticket& operator=(Ticket&&) = default;

    int getId() const {
        return id;
    }

    void setId(int value) {
        id = value;
    }

    int getOwnerId() const {
        return ownerId;
    }

    void setOwnerId(int value) {
        ownerId = value;
    }

    const string& getType() const {
        return type;
    }

    void setType(const string& value) {
        type = value;
    }

    string getStatus() const {
        return state ? state->getStatusName() : "Unknown";
    }

    const string& getName() const {
        return name;
    }

    void setName(const string& value) {
        name = value;
    }

    const string& getCategory() const {
        static const string emptyCategoryName = "";
        return category ? category->getName() : emptyCategoryName;
    }

    std::shared_ptr<TicketCategory> getCategoryObject() const {
        return category;
    }

    void setCategory(const std::shared_ptr<TicketCategory>& value) {
        category = value;
    }

    const string& getText() const {
        return text;
    }

    void setInternalText(const string& value) {
        text = value;
        if (!pendingObserverAction.empty()) {
            notifyObservers(pendingObserverAction, getCurrentLocalDate());
            pendingObserverAction.clear();
        }
    }

    const string& getResponse() const {
        return response;
    }

    void setInternalResponse(const string& value) {
        response = value;
        if (!pendingObserverAction.empty()) {
            notifyObservers(pendingObserverAction, getCurrentLocalDate());
            pendingObserverAction.clear();
        }
    }

    const string& getPublishDate() const {
        return publishDate;
    }

    void setPublishDate(const string& value) {
        publishDate = value;
    }

    void attachObserver(ITicketObserver* observer) {
        observers.push_back(observer);
    }

    void clearObservers() {
        observers.clear();
    }

    void notifyObservers(const string& action, const string& createdAt) const {
        for (size_t i = 0; i < observers.size(); i++) {
            if (observers[i]) {
                observers[i]->onTicketChanged(*this, action, createdAt);
            }
        }
    }

    void setObserverAction(const string& action) {
        pendingObserverAction = action;
    }

    void setState(std::unique_ptr<ITicketState> newState) {
        state = std::move(newState);
        if (!pendingObserverAction.empty()) {
            notifyObservers(pendingObserverAction, getCurrentLocalDate());
            pendingObserverAction.clear();
        }
    }

    bool edit(const string& newText) {
        return state ? state->editTicket(*this, newText) : false;
    }

    bool respond(const string& responseText) {
        return state ? state->addResponse(*this, responseText) : false;
    }

    bool reject() {
        return state ? state->reject(*this) : false;
    }

    void accept(ReportVisitor& visitor) const;

    ~Ticket();
};

class NewState : public ITicketState {
public:
    string getStatusName() const override {
        return "New";
    }

    bool editTicket(Ticket& ticket, const string& newText) override;
    bool addResponse(Ticket& ticket, const string& response) override;
    bool reject(Ticket& ticket) override;
};

class InProgressState : public ITicketState {
public:
    string getStatusName() const override {
        return "InProgress";
    }

    bool editTicket(Ticket& ticket, const string& newText) override;
    bool addResponse(Ticket& ticket, const string& response) override;
    bool reject(Ticket& ticket) override;
};

class ResolvedState : public ITicketState {
public:
    string getStatusName() const override {
        return "Resolved";
    }

    bool editTicket(Ticket& ticket, const string& newText) override;
    bool addResponse(Ticket& ticket, const string& response) override;
    bool reject(Ticket& ticket) override;
};

class RejectedState : public ITicketState {
public:
    string getStatusName() const override {
        return "Rejected";
    }

    bool editTicket(Ticket& ticket, const string& newText) override;
    bool addResponse(Ticket& ticket, const string& response) override;
    bool reject(Ticket& ticket) override;
};

class ReportVisitor {
private:
    int totalUsers = 0;
    int totalTickets = 0;
    int pendingTickets = 0;
    int inProgressTickets = 0;
    int resolvedTickets = 0;
    int rejectedTickets = 0;
    int ticketsWithResponse = 0;
    std::map<string, int> categoryCounts;

public:
    void visit(const User& user) {
        (void)user;
        totalUsers++;
    }

    void visit(const Ticket& ticket) {
        totalTickets++;

        string status = ticket.getStatus();
        if (status == "New") pendingTickets++;
        else if (status == "InProgress") inProgressTickets++;
        else if (status == "Resolved") resolvedTickets++;
        else if (status == "Rejected") rejectedTickets++;
        else pendingTickets++;

        if (!ticket.getResponse().empty()) ticketsWithResponse++;

        string categoryName = ticket.getCategory().empty() ? string("default") : ticket.getCategory();
        categoryCounts[categoryName]++;
    }

    string buildReport() const {
        std::ostringstream out;
        out << "System Report\n";
        out << "Generated at: " << getCurrentLocalDate() << "\n\n";

        out << "1. User Analytics\n";
        out << "Total registered users: " << totalUsers << "\n\n";

        out << "2. Ticket Analytics\n";
        out << "Total created tickets: " << totalTickets << "\n";
        out << "Pending: " << pendingTickets << "\n";
        out << "In Progress / Under Moderation: " << inProgressTickets << "\n";
        out << "Resolved / Accepted: " << resolvedTickets << "\n";
        out << "Rejected: " << rejectedTickets << "\n";
        out << "Tickets with admin response: " << ticketsWithResponse;
        if (totalTickets > 0) {
            double responseRate = (static_cast<double>(ticketsWithResponse) * 100.0) / static_cast<double>(totalTickets);
            out << " (" << std::fixed << std::setprecision(2) << responseRate << "%)";
        }
        out << "\n\n";

        out << "3. Category Insights\n";
        if (categoryCounts.empty()) {
            out << "No category data available.\n";
        } else {
            for (std::map<string, int>::const_iterator it = categoryCounts.begin(); it != categoryCounts.end(); ++it) {
                out << it->first << ": " << it->second << "\n";
            }
        }

        return out.str();
    }
};

static string formatTicketStatusLabel(const string& status) {
    if (status == "New") return "NEW";
    if (status == "InProgress") return "IN PROGRESS";
    if (status == "Resolved") return "RESOLVED";
    if (status == "Rejected") return "REJECTED";
    // if (status == "collecting signatures") return "ЗБІР ПІДПИСІВ";
    return status;
}

void SimpleUser::accept(ReportVisitor& visitor) const {
    visitor.visit(*this);
}

void AdminUser::accept(ReportVisitor& visitor) const {
    visitor.visit(*this);
}

void Ticket::accept(ReportVisitor& visitor) const {
    visitor.visit(*this);
}

Ticket::~Ticket() {}

static std::unique_ptr<ITicketState> createStateFromStatusName(const string& status) {
    if (status == "New" || status == "pending" || status == "new") {
        return std::unique_ptr<ITicketState>(new NewState());
    }
    if (status == "InProgress" || status == "under moderation") {
        return std::unique_ptr<ITicketState>(new InProgressState());
    }
    if (status == "Resolved" || status == "accepted") {
        return std::unique_ptr<ITicketState>(new ResolvedState());
    }
    if (status == "Rejected" || status == "rejected") {
        return std::unique_ptr<ITicketState>(new RejectedState());
    }
    return std::unique_ptr<ITicketState>(new NewState());
}

bool NewState::editTicket(Ticket& ticket, const string& newText) {
    ticket.setInternalText(newText);
    return true;
}

bool NewState::addResponse(Ticket& ticket, const string& response) {
    ticket.setInternalResponse(response);
    ticket.setState(std::unique_ptr<ITicketState>(new ResolvedState()));
    return true;
}

bool NewState::reject(Ticket& ticket) {
    ticket.setState(std::unique_ptr<ITicketState>(new RejectedState()));
    return true;
}

bool InProgressState::editTicket(Ticket& ticket, const string& newText) {
    (void)ticket;
    (void)newText;
    return false;
}

bool InProgressState::addResponse(Ticket& ticket, const string& response) {
    ticket.setInternalResponse(response);
    ticket.setState(std::unique_ptr<ITicketState>(new ResolvedState()));
    return true;
}

bool InProgressState::reject(Ticket& ticket) {
    ticket.setState(std::unique_ptr<ITicketState>(new RejectedState()));
    return true;
}

bool ResolvedState::editTicket(Ticket& ticket, const string& newText) {
    (void)ticket;
    (void)newText;
    return false;
}

bool ResolvedState::addResponse(Ticket& ticket, const string& response) {
    (void)ticket;
    (void)response;
    return false;
}

bool ResolvedState::reject(Ticket& ticket) {
    (void)ticket;
    return false;
}

bool RejectedState::editTicket(Ticket& ticket, const string& newText) {
    (void)ticket;
    (void)newText;
    return false;
}

bool RejectedState::addResponse(Ticket& ticket, const string& response) {
    (void)ticket;
    (void)response;
    return false;
}

bool RejectedState::reject(Ticket& ticket) {
    (void)ticket;
    return false;
}

string BasicTicketPrinter::print(const Ticket& ticket) const {
    std::ostringstream out;
    out << "ID: " << ticket.getId() << "\n";
    out << "Name: " << ticket.getName() << "\n";
    out << "Category: " << (ticket.getCategory().empty() ? string("default") : ticket.getCategory()) << "\n";
    out << "Text: " << ticket.getText() << "\n";
    return out.str();
}

string StatusDecorator::print(const Ticket& ticket) const {
    std::ostringstream out;
    out << "[ STATUS: " << formatTicketStatusLabel(ticket.getStatus()) << " ]\n";
    out << wrapped->print(ticket);
    return out.str();
}

string MetadataDecorator::print(const Ticket& ticket) const {
    std::ostringstream out;
    out << "Owner ID: " << ticket.getOwnerId() << "\n";
    out << "Publication date: " << ticket.getPublishDate() << "\n";
    out << wrapped->print(ticket);
    return out.str();
}

string ResponseDecorator::print(const Ticket& ticket) const {
    std::ostringstream out;
    out << wrapped->print(ticket);
    if (!ticket.getResponse().empty()) {
        out << "================ ADMINISTRATION'S REPLY ================\n";
        out << ticket.getResponse() << "\n";
        out << "=========================================================\n";
    }
    return out.str();
}

static const char SEP = ';';

static string trim(const string& s) {
    size_t b = 0;
    while (b < s.size() && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) b++;
    size_t e = s.size();
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) e--;
    return s.substr(b, e - b);
}

static string sanitizeField(const string& s) {
    // Very simple preservation in CSV-like format; to not break the delimiter,
    // replace ';' with ','
    string out = s;
    std::replace(out.begin(), out.end(), SEP, ',');
    return out;
}

static vector<string> splitBySep(const string& line) {
    vector<string> parts;
    string cur;
    for (size_t i = 0; i < line.size(); i++) {
        char c = line[i];
        if (c == SEP) {
            parts.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    parts.push_back(cur);
    for (size_t i = 0; i < parts.size(); i++) parts[i] = trim(parts[i]);
    return parts;
}

static bool containsString(const vector<string>& items, const string& value) {
    for (size_t i = 0; i < items.size(); i++) {
        if (items[i] == value) return true;
    }
    return false;
}

static string getCurrentLocalDate() {
    std::time_t now = std::time(nullptr);
    std::tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &now);
#else
    std::tm* tmp = std::localtime(&now);
    if (!tmp) return "unknown";
    localTime = *tmp;
#endif

    std::ostringstream out;
    out << std::put_time(&localTime, "%Y-%m-%d");
    return out.str();
}

static string getCurrentLocalTimestampForFile() {
    std::time_t now = std::time(nullptr);
    std::tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &now);
#else
    std::tm* tmp = std::localtime(&now);
    if (!tmp) return "unknown";
    localTime = *tmp;
#endif

    std::ostringstream out;
    out << std::put_time(&localTime, "%Y-%m-%d_%H-%M-%S");
    return out.str();
}

static bool fileExists(const string& path) {
    std::ifstream f(path.c_str());
    return f.good();
}

static void ensureFile(const string& path) {
    if (fileExists(path)) return;
    std::ofstream f(path.c_str());
    // create empty file
}

static int nextUserId(const UserStorage& users) {
    int mx = 0;
    for (size_t i = 0; i < users.size(); i++) mx = std::max(mx, users[i]->getId());
    return mx + 1;
}

static int nextTicketId(const vector<Ticket>& tickets) {
    int mx = 0;
    for (size_t i = 0; i < tickets.size(); i++) mx = std::max(mx, tickets[i].getId());
    return mx + 1;
}

static User* findUserByPhone(UserStorage& users, const string& phone) {
    for (size_t i = 0; i < users.size(); i++) {
        if (users[i]->getPhone() == phone) return users[i].get();
    }
    return nullptr;
}

static const User* findUserById(const UserStorage& users, int id) {
    for (size_t i = 0; i < users.size(); i++) {
        if (users[i]->getId() == id) return users[i].get();
    }
    return nullptr;
}

static Ticket* findTicketById(vector<Ticket>& tickets, int id) {
    for (size_t i = 0; i < tickets.size(); i++) {
        if (tickets[i].getId() == id) return &tickets[i];
    }
    return nullptr;
}

static string readLine(const string& prompt) {
    cout << prompt;
    string s;
    std::getline(cin, s);
    return s;
}

static int readInt(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        s = trim(s);
        if (s.empty()) continue;
        bool ok = true;
        for (size_t i = 0; i < s.size(); i++) {
            if (s[i] < '0' || s[i] > '9') {
                ok = false;
                break;
            }
        }
        if (!ok) {
            cout << "Enter an integer.\n";
            continue;
        }
        try {
            return std::stoi(s);
        } catch (...) {
            cout << "Invalid number.\n";
        }
    }
}

static char readSingleCharChoice(const string& prompt) {
    string s = readLine(prompt);
    s = trim(s);
    if (s.size() != 1) return '\0';
    return s[0];
}

static void pause() {
    cout << "Press Enter to continue...";
    string tmp;
    std::getline(cin, tmp);
}

static void clearScreen() {
    // For Windows console (as requested)
    system("cls");
}

static bool isValidUaPhone10(const string& phone) {
    if (phone.size() != 10) return false;
    if (phone[0] != '0') return false;
    for (size_t i = 0; i < phone.size(); i++) {
        if (phone[i] < '0' || phone[i] > '9') return false;
    }
    return true;
}

static bool isValidFullName(const string& fullName) {
    return trim(fullName).size() > 3;
}

static bool isValidPassword(const string& password) {
    return password.size() >= 8;
}

static bool isPhoneTakenByAnotherUser(const UserStorage& users, int myId, const string& phone) {
    for (size_t i = 0; i < users.size(); i++) {
        if (users[i]->getId() != myId && users[i]->getPhone() == phone) return true;
    }
    return false;
}

static bool loadUsers(const string& path, UserStorage& users) {
    users.clear();
    ensureFile(path);
    std::ifstream f(path.c_str());
    if (!f.is_open()) return false;

    string line;
    while (std::getline(f, line)) {
        line = trim(line);
        if (line.empty()) continue;
        vector<string> p = splitBySep(line);
        // id;phone;fullName;password;role
        if (p.size() < 5) continue;

        int id = 0;
        try {
            id = std::stoi(p[0]);
        } catch (...) {
            continue;
        }
        string role = p[4];
        if (role != "User" && role != "Admin") role = "User";
        users.push_back(createUser(role, id, p[1], p[2], p[3]));
    }
    return true;
}

static bool saveUsers(const string& path, const UserStorage& users) {
    std::ofstream f(path.c_str(), std::ios::trunc);
    if (!f.is_open()) return false;
    for (size_t i = 0; i < users.size(); i++) {
        const User& u = *users[i];
        f << u.getId() << SEP
          << sanitizeField(u.getPhone()) << SEP
          << sanitizeField(u.getFullName()) << SEP
          << sanitizeField(u.getPassword()) << SEP
          << sanitizeField(u.getRole()) << "\n";
    }
    return true;
}

static void showMyData(const User& u) {
    cout << "ID: " << u.getId() << "\n";
    cout << "Phone: " << u.getPhone() << "\n";
    cout << "Full name: " << u.getFullName() << "\n";
    cout << "Role: " << u.getRole() << "\n";
}

static void myDataMenu(UserStorage& users, User& currentUser, const string& usersPath) {
    while (true) {
        clearScreen();
        cout << "=== My data ===\n\n";
        showMyData(currentUser);

        cout << "\n1) Edit data\n";
        cout << "0) Back\n";

        char c = readSingleCharChoice("Your choice: ");
        if (c == '\0') {
            cout << "Invalid choice.\n";
            pause();
            continue;
        }

        if (c == '0') return;
        if (c != '1') {
            cout << "Invalid choice.\n";
            pause();
            continue;
        }

        clearScreen();
        cout << "=== Edit my data ===\n\n";
        showMyData(currentUser);

        cout << "\nChoose what to change:\n";
        cout << "1) Full name\n";
        cout << "2) Password\n";
        cout << "3) Phone\n";
        cout << "0) Cancel\n";

        char field = readSingleCharChoice("Your choice: ");
        if (field == '0') continue; // back to My data screen
        if (field != '1' && field != '2' && field != '3') {
            cout << "Invalid choice.\n";
            pause();
            continue;
        }

        string confirm = readLine("Enter your current password to confirm: ");
        if (confirm != currentUser.getPassword()) {
            cout << "Confirmation failed. Wrong password.\n";
            pause();
            continue;
        }

        if (field == '1') {
            string newName;
            while (true) {
                newName = readLine("Enter new full name: ");
                if (!isValidFullName(newName)) {
                    cout << "Invalid full name. It must be longer than 3 characters.\n";
                    continue;
                }
                newName = trim(newName);
                break;
            }
            currentUser.setFullName(newName);
        } else if (field == '2') {
            string newPass;
            while (true) {
                newPass = readLine("Enter new password (at least 8 characters long): ");
                if (!isValidPassword(newPass)) {
                    cout << "Invalid password. It must be at least 8 characters long.\n";
                    continue;
                }
                break;
            }
            currentUser.setPassword(newPass);
        } else if (field == '3') {
            string newPhone;
            while (true) {
                newPhone = trim(readLine("Enter new phone (10 digits, starts with 0): "));
                if (!isValidUaPhone10(newPhone)) {
                    cout << "Invalid phone. It must be exactly 10 digits and start with 0.\n";
                    continue;
                }
                if (isPhoneTakenByAnotherUser(users, currentUser.getId(), newPhone)) {
                    cout << "User with this phone already exists.\n";
                    continue;
                }
                break;
            }
            currentUser.setPhone(newPhone);
        }

        if (!saveUsers(usersPath, users)) {
            cout << "Error saving users.txt\n";
            pause();
            continue;
        }

        cout << "Data updated successfully.\n";
        pause();
        // return to My data screen
    }
}

static bool loadCategories(const string& path, vector<string>& categories, CategoryFactory& categoryFactory) {
    categories.clear();
    ensureFile(path);
    std::ifstream f(path.c_str());
    if (!f.is_open()) return false;

    string line;
    while (std::getline(f, line)) {
        line = trim(line);
        if (line.empty()) continue;
        vector<string> parts = splitBySep(line);
        string name = parts[0];
        string description = parts.size() >= 2 ? parts[1] : "General description";
        string department = parts.size() >= 3 ? parts[2] : "General department";

        if (!containsString(categories, name)) categories.push_back(name);
        categoryFactory.upsertCategory(name, description, department);
    }
    if (!containsString(categories, "default")) categories.insert(categories.begin(), "default");
    categoryFactory.upsertCategory("default", "General description", "General department");
    return true;
}

static bool saveCategories(const string& path, const vector<string>& categories, CategoryFactory& categoryFactory) {
    std::ofstream f(path.c_str(), std::ios::trunc);
    if (!f.is_open()) return false;
    for (size_t i = 0; i < categories.size(); i++) {
        string c = trim(categories[i]);
        if (c.empty()) continue;
        std::shared_ptr<TicketCategory> category = categoryFactory.getCategory(c);
        f << sanitizeField(category->getName()) << SEP
          << sanitizeField(category->getDescription()) << SEP
          << sanitizeField(category->getDepartment()) << "\n";
    }
    return true;
}

static int chooseCategoryIndex(const vector<string>& categories, const string& prompt) {
    while (true) {
        cout << prompt << "\n";
        for (size_t i = 0; i < categories.size(); i++) {
            cout << (i + 1) << ") " << categories[i] << "\n";
        }
        cout << "0) Cancel\n";
        int c = readInt("Your choice: ");
        if (c == 0) return -1;
        if (c >= 1 && static_cast<size_t>(c) <= categories.size()) return c - 1;
        cout << "Invalid choice.\n";
    }
}

static int chooseCategoryIndexWithDetails(const vector<string>& categories, CategoryFactory& categoryFactory, const string& prompt) {
    while (true) {
        cout << prompt << "\n";
        for (size_t i = 0; i < categories.size(); i++) {
            std::shared_ptr<TicketCategory> category = categoryFactory.getCategory(categories[i]);
            cout << (i + 1) << ") " << category->getName() << "\n";
            cout << "   Description: " << category->getDescription() << "\n";
            cout << "   Department: " << category->getDepartment() << "\n";
        }
        cout << "0) Cancel\n";
        int c = readInt("Your choice: ");
        if (c == 0) return -1;
        if (c >= 1 && static_cast<size_t>(c) <= categories.size()) return c - 1;
        cout << "Invalid choice.\n";
    }
}

static int findCategoryIndexByName(const vector<string>& categories, const string& name) {
    for (size_t i = 0; i < categories.size(); i++) {
        if (categories[i] == name) return static_cast<int>(i);
    }
    return -1;
}

static void replaceCategoryReferences(vector<Ticket>& tickets, const string& oldName, const std::shared_ptr<TicketCategory>& newCategory) {
    for (size_t i = 0; i < tickets.size(); i++) {
        if (tickets[i].getCategory() == oldName) {
            tickets[i].setCategory(newCategory);
        }
    }
}

static bool saveTickets(const string& path, const vector<Ticket>& tickets) {
    std::ofstream f(path.c_str(), std::ios::trunc);
    if (!f.is_open()) return false;
    for (size_t i = 0; i < tickets.size(); i++) {
        const Ticket& t = tickets[i];
        f << t.getId() << SEP
          << t.getOwnerId() << SEP
          << sanitizeField(t.getType()) << SEP
          << sanitizeField(t.getStatus()) << SEP
          << sanitizeField(t.getName()) << SEP
          << sanitizeField(t.getCategoryObject() ? t.getCategoryObject()->getName() : string("default")) << SEP
          << sanitizeField(t.getText()) << SEP
          << sanitizeField(t.getResponse()) << SEP
          << sanitizeField(t.getPublishDate()) << "\n";
    }
    return true;
}

static bool loadNotifications(const string& path, vector<Notification>& notifications) {
    notifications.clear();
    ensureFile(path);
    std::ifstream f(path.c_str());
    if (!f.is_open()) return false;

    string line;
    while (std::getline(f, line)) {
        line = trim(line);
        if (line.empty()) continue;
        vector<string> p = splitBySep(line);
        if (p.size() < 3) continue;

        Notification notification;
        try {
            notification.setUserId(std::stoi(p[0]));
        } catch (...) {
            continue;
        }
        if (p.size() >= 4) {
            try {
                notification.setTicketId(std::stoi(p[1]));
            } catch (...) {
                notification.setTicketId(0);
            }
            notification.setCreatedAt(p[2]);
            notification.setMessage(p[3]);
        } else {
            notification.setTicketId(0);
            notification.setCreatedAt(p[1]);
            notification.setMessage(p[2]);
        }
        notifications.push_back(notification);
    }
    return true;
}

static bool saveNotifications(const string& path, const vector<Notification>& notifications) {
    std::ofstream f(path.c_str(), std::ios::trunc);
    if (!f.is_open()) return false;
    for (size_t i = 0; i < notifications.size(); i++) {
        f << notifications[i].getUserId() << SEP
          << notifications[i].getTicketId() << SEP
          << sanitizeField(notifications[i].getCreatedAt()) << SEP
          << sanitizeField(notifications[i].getMessage()) << "\n";
    }
    return true;
}

class NotificationCenter : public ITicketObserver {
private:
    vector<Notification>& notifications;

public:
    explicit NotificationCenter(vector<Notification>& notificationsValue)
        : notifications(notificationsValue) {}

    void onTicketChanged(const Ticket& ticket, const string& action, const string& createdAt) override {
        notifications.push_back(Notification(ticket.getOwnerId(), ticket.getId(), action, createdAt));
    }
};


static void showCategoryDetails(int categoryId, const TicketCategory& category) {
    cout << "Category ID: " << categoryId << "\n";
    cout << "Name: " << category.getName() << "\n";
    cout << "Description: " << category.getDescription() << "\n";
    cout << "Department: " << category.getDepartment() << "\n";
}

static bool addCategoryPage(vector<string>& categories, CategoryFactory& categoryFactory, const string& categoriesPath) {
    clearScreen();
    cout << "=== Add Category ===\n\n";

    string name;
    while (true) {
        name = trim(readLine("Category name: "));
        if (name.empty()) {
            cout << "Category name cannot be empty.\n";
            continue;
        }
        if (containsString(categories, name)) {
            cout << "This category already exists.\n";
            continue;
        }
        break;
    }

    string description = trim(readLine("Description: "));
    if (description.empty()) description = "General description";

    string department = trim(readLine("Department: "));
    if (department.empty()) department = "General department";

    categories.push_back(name);
    categoryFactory.upsertCategory(name, description, department);
    if (!saveCategories(categoriesPath, categories, categoryFactory)) {
        cout << "Error saving categories.txt\n";
        categories.pop_back();
        categoryFactory.removeCategory(name);
        return false;
    }

    cout << "Category added.\n";
    return true;
}

static bool editCategoryPage(vector<string>& categories, vector<Ticket>& tickets, CategoryFactory& categoryFactory, int categoryIndex, const string& categoriesPath, const string& ticketsPath) {
    if (categoryIndex < 0 || static_cast<size_t>(categoryIndex) >= categories.size()) return false;

    string originalName = categories[static_cast<size_t>(categoryIndex)];
    std::shared_ptr<TicketCategory> currentCategory = categoryFactory.getCategory(originalName);

    while (true) {
        clearScreen();
        cout << "=== Edit Category ===\n\n";
        showCategoryDetails(categoryIndex + 1, *currentCategory);
        cout << "\n1) Edit name\n";
        cout << "2) Edit description\n";
        cout << "3) Edit department\n";
        cout << "0) Cancel\n";

        char c = readSingleCharChoice("Your choice: ");
        if (c == '0') return false;

        string newName = currentCategory->getName();
        string newDescription = currentCategory->getDescription();
        string newDepartment = currentCategory->getDepartment();

        if (c == '1') {
            if (originalName == "default") {
                cout << "Default category name cannot be changed.\n";
                pause();
                continue;
            }
            while (true) {
                newName = trim(readLine("New name: "));
                if (newName.empty()) {
                    cout << "Category name cannot be empty.\n";
                    continue;
                }
                if (newName != originalName && containsString(categories, newName)) {
                    cout << "This category already exists.\n";
                    continue;
                }
                break;
            }
        } else if (c == '2') {
            newDescription = trim(readLine("New description: "));
            if (newDescription.empty()) newDescription = "General description";
        } else if (c == '3') {
            newDepartment = trim(readLine("New department: "));
            if (newDepartment.empty()) newDepartment = "General department";
        } else {
            cout << "Invalid choice.\n";
            pause();
            continue;
        }

        std::shared_ptr<TicketCategory> updatedCategory = categoryFactory.upsertCategory(newName, newDescription, newDepartment);
        replaceCategoryReferences(tickets, originalName, updatedCategory);
        categories[static_cast<size_t>(categoryIndex)] = newName;
        if (newName != originalName) {
            categoryFactory.removeCategory(originalName);
        }

        bool ok1 = saveCategories(categoriesPath, categories, categoryFactory);
        bool ok2 = saveTickets(ticketsPath, tickets);
        if (!ok1) cout << "Error saving categories.txt\n";
        if (!ok2) cout << "Error saving tickets.txt\n";
        if (!ok1 || !ok2) return false;

        cout << "Category updated.\n";
        pause();
        return true;
    }
}

static bool deleteCategoryPage(vector<string>& categories, vector<Ticket>& tickets, CategoryFactory& categoryFactory, int categoryIndex, const string& categoriesPath, const string& ticketsPath) {
    if (categoryIndex < 0 || static_cast<size_t>(categoryIndex) >= categories.size()) return false;

    string toDelete = categories[static_cast<size_t>(categoryIndex)];
    if (toDelete == "default") {
        cout << "You cannot delete category 'default'.\n";
        return false;
    }

    cout << "\nWarning: all tickets with category '" << toDelete << "' will be moved to category 'default'.\n";
    cout << "Delete this category?\n";
    cout << "1) Yes\n";
    cout << "0) No\n";
    char confirm = readSingleCharChoice("Your choice: ");
    if (confirm != '1') return false;

    replaceCategoryReferences(tickets, toDelete, categoryFactory.getCategory("default"));
    categories.erase(categories.begin() + categoryIndex);
    categoryFactory.removeCategory(toDelete);

    bool ok1 = saveCategories(categoriesPath, categories, categoryFactory);
    bool ok2 = saveTickets(ticketsPath, tickets);
    if (!ok1) cout << "Error saving categories.txt\n";
    if (!ok2) cout << "Error saving tickets.txt\n";
    if (!ok1 || !ok2) return false;

    cout << "Category deleted.\n";
    return true;
}

static void categoryDetailsMenu(vector<string>& categories, vector<Ticket>& tickets, CategoryFactory& categoryFactory, int categoryIndex, const string& categoriesPath, const string& ticketsPath) {
    while (true) {
        if (categoryIndex < 0 || static_cast<size_t>(categoryIndex) >= categories.size()) {
            cout << "Category not found.\n";
            pause();
            return;
        }

        clearScreen();
        std::shared_ptr<TicketCategory> category = categoryFactory.getCategory(categories[static_cast<size_t>(categoryIndex)]);
        cout << "=== Category Details ===\n\n";
        showCategoryDetails(categoryIndex + 1, *category);
        cout << "\n1) Edit category\n";
        cout << "2) Delete category\n";
        cout << "0) Back\n";

        char c = readSingleCharChoice("Your choice: ");
        if (c == '0') return;
        if (c == '1') {
            editCategoryPage(categories, tickets, categoryFactory, categoryIndex, categoriesPath, ticketsPath);
            continue;
        }
        if (c == '2') {
            if (deleteCategoryPage(categories, tickets, categoryFactory, categoryIndex, categoriesPath, ticketsPath)) {
                pause();
                return;
            }
            pause();
            continue;
        }

        cout << "Invalid choice.\n";
        pause();
    }
}

static void adminManageCategories(vector<string>& categories, vector<Ticket>& tickets, CategoryFactory& categoryFactory, const string& categoriesPath, const string& ticketsPath) {
    const size_t pageSize = 6;
    size_t page = 0;

    while (true) {
        clearScreen();
        cout << "=== Manage Categories ===\n\n";

        if (categories.empty()) {
            cout << "No categories.\n\n";
            cout << "1) Add category\n";
            cout << "0) Back\n";
            char emptyChoice = readSingleCharChoice("Your choice: ");
            if (emptyChoice == '0') return;
            if (emptyChoice == '1') {
                addCategoryPage(categories, categoryFactory, categoriesPath);
                pause();
                continue;
            }
            cout << "Invalid choice.\n";
            pause();
            continue;
        }

        size_t totalPages = (categories.size() + pageSize - 1) / pageSize;
        if (page >= totalPages) page = totalPages - 1;

        size_t start = page * pageSize;
        size_t end = std::min(start + pageSize, categories.size());
        cout << "Page " << (page + 1) << " of " << totalPages << "\n\n";
        for (size_t i = start; i < end; i++) {
            cout << "ID: " << (i + 1) << " | Name: " << categories[i] << "\n";
        }

        cout << "\n1) Open category by ID\n";
        cout << "2) Add category\n";
        if (page + 1 < totalPages) cout << "3) Next page\n";
        if (page > 0) cout << "4) Previous page\n";
        cout << "0) Back\n";

        char c = readSingleCharChoice("Your choice: ");
        if (c == '0') return;
        if (c == '1') {
            int id = readInt("Enter category ID: ");
            if (id < 1 || static_cast<size_t>(id) > categories.size()) {
                cout << "Invalid category ID.\n";
                pause();
                continue;
            }
            categoryDetailsMenu(categories, tickets, categoryFactory, id - 1, categoriesPath, ticketsPath);
            continue;
        }
        if (c == '2') {
            addCategoryPage(categories, categoryFactory, categoriesPath);
            pause();
            continue;
        }
        if (c == '3') {
            if (page + 1 < totalPages) page++;
            else {
                cout << "No next page.\n";
                pause();
            }
            continue;
        }
        if (c == '4') {
            if (page > 0) page--;
            else {
                cout << "No previous page.\n";
                pause();
            }
            continue;
        }

        cout << "Invalid choice.\n";
        pause();
    }
}

static bool loadTickets(const string& path, vector<Ticket>& tickets, CategoryFactory& categoryFactory) {
    tickets.clear();
    ensureFile(path);
    std::ifstream f(path.c_str());
    if (!f.is_open()) return false;

    string line;
    while (std::getline(f, line)) {
        line = trim(line);
        if (line.empty()) continue;
        vector<string> p = splitBySep(line);
        // v2: id;ownerId;type;status;name;category;text;response;publishDate
        // v1: id;ownerId;type;status;text;response;publishDate
        if (p.size() < 7) continue;

        Ticket t;
        try {
            t.setId(std::stoi(p[0]));
            t.setOwnerId(std::stoi(p[1]));
        } catch (...) {
            continue;
        }
        t.setType(p[2]);
        t.setState(createStateFromStatusName(p[3]));
        if (p.size() >= 9) {
            t.setName(p[4]);
            t.setCategory(categoryFactory.getCategory(p[5]));
            t.setInternalText(p[6]);
            t.setInternalResponse(p[7]);
            t.setPublishDate(p[8]);
        } else {
            t.setName("");
            t.setCategory(categoryFactory.getCategory("default"));
            t.setInternalText(p[4]);
            t.setInternalResponse(p[5]);
            t.setPublishDate(p[6]);
        }
        tickets.push_back(std::move(t));
    }
    return true;
}

class TextDatabaseFacade {
private:
    string usersPath;
    string ticketsPath;
    string categoriesPath;
    string notificationsPath;
    CategoryFactory& categoryFactory;

public:
    TextDatabaseFacade(const string& usersPathValue, const string& ticketsPathValue, const string& categoriesPathValue, const string& notificationsPathValue, CategoryFactory& categoryFactoryValue)
        : usersPath(usersPathValue), ticketsPath(ticketsPathValue), categoriesPath(categoriesPathValue), notificationsPath(notificationsPathValue), categoryFactory(categoryFactoryValue) {}

    bool loadUsers(UserStorage& users) const {
        return ::loadUsers(usersPath, users);
    }

    bool saveUsers(const UserStorage& users) const {
        return ::saveUsers(usersPath, users);
    }

    bool loadTickets(vector<Ticket>& tickets) const {
        return ::loadTickets(ticketsPath, tickets, categoryFactory);
    }

    bool saveTickets(const vector<Ticket>& tickets) const {
        return ::saveTickets(ticketsPath, tickets);
    }

    bool loadCategories(vector<string>& categories) const {
        return ::loadCategories(categoriesPath, categories, categoryFactory);
    }

    bool saveCategories(const vector<string>& categories) const {
        return ::saveCategories(categoriesPath, categories, categoryFactory);
    }

    bool loadNotifications(vector<Notification>& notifications) const {
        return ::loadNotifications(notificationsPath, notifications);
    }

    bool saveNotifications(const vector<Notification>& notifications) const {
        return ::saveNotifications(notificationsPath, notifications);
    }

    const User* getUserById(const UserStorage& users, int id) const {
        return ::findUserById(users, id);
    }

    Ticket* getTicketById(vector<Ticket>& tickets, int id) const {
        return ::findTicketById(tickets, id);
    }

    bool updateTicketStatus(vector<Ticket>& tickets, int ticketId, const string& newStatus) const {
        Ticket* ticket = getTicketById(tickets, ticketId);
        if (!ticket) return false;
        ticket->setState(createStateFromStatusName(newStatus));
        return saveTickets(tickets);
    }
};

class ITicketAccess {
public:
    virtual ~ITicketAccess() {}
    virtual bool updateStatus(vector<Ticket>& tickets, int ticketId, const string& newStatus) = 0;
    virtual bool writeResponse(vector<Ticket>& tickets, int ticketId, const string& response) = 0;
    virtual bool editText(vector<Ticket>& tickets, int ticketId, const string& newText) = 0;
    virtual bool deleteTicket(vector<Ticket>& tickets, int ticketId) = 0;
    virtual bool changeCategory(vector<Ticket>& tickets, int ticketId, const std::shared_ptr<TicketCategory>& category) = 0;
};

class TicketService : public ITicketAccess {
private:
    TextDatabaseFacade& database;

public:
    explicit TicketService(TextDatabaseFacade& databaseValue)
        : database(databaseValue) {}

    bool updateStatus(vector<Ticket>& tickets, int ticketId, const string& newStatus) override {
        return database.updateTicketStatus(tickets, ticketId, newStatus);
    }

    bool writeResponse(vector<Ticket>& tickets, int ticketId, const string& response) override {
        Ticket* ticket = database.getTicketById(tickets, ticketId);
        if (!ticket) return false;
        if (!ticket->respond(response)) return false;
        return database.saveTickets(tickets);
    }

    bool editText(vector<Ticket>& tickets, int ticketId, const string& newText) override {
        Ticket* ticket = database.getTicketById(tickets, ticketId);
        if (!ticket) return false;
        if (!ticket->edit(newText)) return false;
        return database.saveTickets(tickets);
    }

    bool deleteTicket(vector<Ticket>& tickets, int ticketId) override {
        size_t idx = tickets.size();
        for (size_t i = 0; i < tickets.size(); i++) {
            if (tickets[i].getId() == ticketId) {
                idx = i;
                break;
            }
        }
        if (idx == tickets.size()) return false;
        tickets.erase(tickets.begin() + static_cast<long long>(idx));
        return database.saveTickets(tickets);
    }

    bool changeCategory(vector<Ticket>& tickets, int ticketId, const std::shared_ptr<TicketCategory>& category) override {
        Ticket* ticket = database.getTicketById(tickets, ticketId);
        if (!ticket) return false;
        ticket->setCategory(category);
        return database.saveTickets(tickets);
    }
};

class TicketProxy : public ITicketAccess {
private:
    const User& currentUser;
    ITicketAccess& service;

public:
    TicketProxy(const User& currentUserValue, ITicketAccess& serviceValue)
        : currentUser(currentUserValue), service(serviceValue) {}

    bool updateStatus(vector<Ticket>& tickets, int ticketId, const string& newStatus) override {
        (void)newStatus;
        Ticket* ticket = findTicketById(tickets, ticketId);
        if (!ticket) {
            cout << "Record not found.\n";
            return false;
        }
        if (!currentUser.isAdmin()) {
            cout << "Access denied. Only admins can change record status.\n";
            return false;
        }
        return service.updateStatus(tickets, ticketId, newStatus);
    }

    bool writeResponse(vector<Ticket>& tickets, int ticketId, const string& response) override {
        (void)response;
        Ticket* ticket = findTicketById(tickets, ticketId);
        if (!ticket) {
            cout << "Record not found.\n";
            return false;
        }
        if (!currentUser.isAdmin()) {
            cout << "Access denied. Only admins can write a response.\n";
            return false;
        }
        return service.writeResponse(tickets, ticketId, response);
    }

    bool editText(vector<Ticket>& tickets, int ticketId, const string& newText) override {
        (void)newText;
        Ticket* ticket = findTicketById(tickets, ticketId);
        if (!ticket) {
            cout << "Record not found.\n";
            return false;
        }
        if (ticket->getOwnerId() != currentUser.getId()) {
            cout << "Access denied. You are not the owner of this record.\n";
            return false;
        }
        if (ticket->getStatus() != "New") {
            cout << "Editing is allowed only in 'New' status.\n";
            return false;
        }
        return service.editText(tickets, ticketId, newText);
    }

    bool deleteTicket(vector<Ticket>& tickets, int ticketId) override {
        Ticket* ticket = findTicketById(tickets, ticketId);
        if (!ticket) {
            cout << "Record not found.\n";
            return false;
        }
        if (currentUser.isAdmin()) {
            return service.deleteTicket(tickets, ticketId);
        }
        if (ticket->getOwnerId() != currentUser.getId()) {
            cout << "Access denied. You are not the owner of this record.\n";
            return false;
        }
        if (ticket->getStatus() != "New") {
            cout << "Deletion is allowed only in 'New' status.\n";
            return false;
        }
        return service.deleteTicket(tickets, ticketId);
    }

    bool changeCategory(vector<Ticket>& tickets, int ticketId, const std::shared_ptr<TicketCategory>& category) override {
        Ticket* ticket = findTicketById(tickets, ticketId);
        if (!ticket) {
            cout << "Record not found.\n";
            return false;
        }
        if (!currentUser.isAdmin()) {
            if (ticket->getOwnerId() != currentUser.getId()) {
                cout << "Access denied. You are not the owner of this record.\n";
                return false;
            }
            if (ticket->getStatus() != "New") {
                cout << "You can change category only in 'New' status.\n";
                return false;
            }
        }
        return service.changeCategory(tickets, ticketId, category);
    }
};

static void ensureDefaultAdmin(UserStorage& users, const string& usersPath) {
    bool hasAdmin = false;
    for (size_t i = 0; i < users.size(); i++) {
        if (users[i]->isAdmin()) {
            hasAdmin = true;
            break;
        }
    }
    if (hasAdmin) return;

    UserPtr admin = createUser("Admin");
    admin->setId(nextUserId(users));
    admin->setPhone("0000000000");
    admin->setFullName("Default Admin");
    admin->setPassword("administrator");
    users.push_back(std::move(admin));
    saveUsers(usersPath, users);
}

static void printTicket(const Ticket& ticket, const ITicketPrinter& printer, const UserStorage& users) {
    cout << printer.print(ticket);
    const User* owner = findUserById(users, ticket.getOwnerId());
    cout << "Owner full name: " << (owner ? owner->getFullName() : string("(unknown)")) << "\n";
    cout << "Owner phone: " << (owner ? owner->getPhone() : string("(unknown)")) << "\n";
}

static string makeShortPreview(const string& text, size_t limit) {
    if (text.size() <= limit) return text;
    return text.substr(0, limit);
}

class TicketListStrategy {
public:
    virtual ~TicketListStrategy() {}
    virtual vector<int> buildTicketIds(const vector<Ticket>& tickets) const = 0;
};

class SortByIdStrategy : public TicketListStrategy {
public:
    vector<int> buildTicketIds(const vector<Ticket>& tickets) const override {
        vector<int> ids;
        for (size_t i = 0; i < tickets.size(); i++) ids.push_back(tickets[i].getId());
        std::sort(ids.begin(), ids.end());
        return ids;
    }
};

class SortByDateStrategy : public TicketListStrategy {
public:
    vector<int> buildTicketIds(const vector<Ticket>& tickets) const override {
        vector<int> indices;
        for (size_t i = 0; i < tickets.size(); i++) indices.push_back(static_cast<int>(i));
        std::sort(indices.begin(), indices.end(), [&tickets](int a, int b) {
            if (tickets[static_cast<size_t>(a)].getPublishDate() == tickets[static_cast<size_t>(b)].getPublishDate()) {
                return tickets[static_cast<size_t>(a)].getId() < tickets[static_cast<size_t>(b)].getId();
            }
            return tickets[static_cast<size_t>(a)].getPublishDate() > tickets[static_cast<size_t>(b)].getPublishDate();
        });

        vector<int> ids;
        for (size_t i = 0; i < indices.size(); i++) ids.push_back(tickets[static_cast<size_t>(indices[i])].getId());
        return ids;
    }
};

class SortByStatusStrategy : public TicketListStrategy {
private:
    static int getStatusOrder(const string& status) {
        if (status == "New") return 0;
        if (status == "InProgress") return 1;
        if (status == "Resolved") return 2;
        if (status == "Rejected") return 3;
        return 4;
    }

public:
    vector<int> buildTicketIds(const vector<Ticket>& tickets) const override {
        vector<int> indices;
        for (size_t i = 0; i < tickets.size(); i++) indices.push_back(static_cast<int>(i));
        std::sort(indices.begin(), indices.end(), [&tickets](int a, int b) {
            int leftOrder = getStatusOrder(tickets[static_cast<size_t>(a)].getStatus());
            int rightOrder = getStatusOrder(tickets[static_cast<size_t>(b)].getStatus());
            if (leftOrder == rightOrder) {
                return tickets[static_cast<size_t>(a)].getId() < tickets[static_cast<size_t>(b)].getId();
            }
            return leftOrder < rightOrder;
        });

        vector<int> ids;
        for (size_t i = 0; i < indices.size(); i++) ids.push_back(tickets[static_cast<size_t>(indices[i])].getId());
        return ids;
    }
};

class FilterByIdStrategy : public TicketListStrategy {
private:
    int targetId;

public:
    explicit FilterByIdStrategy(int targetIdValue)
        : targetId(targetIdValue) {}

    vector<int> buildTicketIds(const vector<Ticket>& tickets) const override {
        vector<int> ids;
        for (size_t i = 0; i < tickets.size(); i++) {
            if (tickets[i].getId() == targetId) {
                ids.push_back(targetId);
                break;
            }
        }
        return ids;
    }
};

static void showInvalidTicketIdMessage() {
    cout << "You entered an invalid record ID. Press Enter to continue...";
    string tmp;
    std::getline(cin, tmp);
}

static bool confirmTicketDeletion() {
    cout << "Are you sure you want to delete the selected record?\n";
    cout << "1) Confirm\n";
    cout << "0) Cancel\n";
    char confirm = readSingleCharChoice("Your choice: ");
    if (confirm == '1') return true;
    if (confirm == '0') {
        cout << "Canceled.\n";
        return false;
    }

    cout << "Invalid choice. Deletion canceled.\n";
    return false;
}

static bool adminChangeStatusForTicket(Ticket& ticket, const User& currentUser, TextDatabaseFacade& database, vector<Ticket>& tickets, vector<Notification>& notifications) {
    cout << "Current status: " << ticket.getStatus() << "\n";
    if (ticket.getStatus() == "Resolved" || ticket.getStatus() == "Rejected") {
        cout << "Action is not allowed for the current ticket status.\n";
        return false;
    }

    cout << "Choose action:\n";
    cout << "0) Cancel\n";
    if (ticket.getStatus() == "New") {
        cout << "1) Take into work\n";
    }
    cout << "2) Reject\n";
    char c = readSingleCharChoice("Your choice: ");
    if (c == '0') {
        cout << "Canceled.\n";
        return false;
    }

    TicketService service(database);
    TicketProxy proxy(currentUser, service);
    NotificationCenter notificationCenter(notifications);
    ticket.attachObserver(&notificationCenter);
    bool ok = false;
    if (ticket.getStatus() == "New" && c == '1') {
        ticket.setObserverAction("Status changed to 'InProgress'");
        ok = proxy.updateStatus(tickets, ticket.getId(), "InProgress");
    } else if (c == '2') {
        ticket.setObserverAction("Status changed to 'Rejected'");
        ok = ticket.reject() && database.saveTickets(tickets);
    } else {
        cout << "Invalid choice.\n";
        ticket.setObserverAction("");
        ticket.clearObservers();
        return false;
    }
    ticket.clearObservers();
    if (!ok) {
        ticket.setObserverAction("");
        cout << "Action is not allowed for the current ticket status.\n";
        return false;
    }
    database.saveNotifications(notifications);

    cout << "Status updated.\n";
    return true;
}

static bool adminWriteResponseForTicket(Ticket& ticket, const User& currentUser, TextDatabaseFacade& database, vector<Ticket>& tickets, vector<Notification>& notifications) {
    cout << "Current response: " << (ticket.getResponse().empty() ? string("(none)") : ticket.getResponse()) << "\n";
    string resp = readLine("Enter response: ");
    TicketService service(database);
    TicketProxy proxy(currentUser, service);
    NotificationCenter notificationCenter(notifications);
    ticket.attachObserver(&notificationCenter);
    ticket.setObserverAction("Response was added or updated");
    if (!proxy.writeResponse(tickets, ticket.getId(), resp)) {
        ticket.setObserverAction("");
        ticket.clearObservers();
        cout << "Action is not allowed for the current ticket status.\n";
        return false;
    }
    ticket.clearObservers();
    database.saveNotifications(notifications);

    cout << "Response saved.\n";
    return true;
}

static bool adminDeleteTicketById(vector<Ticket>& tickets, const User& currentUser, int id, TextDatabaseFacade& database, vector<Notification>& notifications) {
    size_t idx = tickets.size();
    for (size_t i = 0; i < tickets.size(); i++) {
        if (tickets[i].getId() == id) {
            idx = i;
            break;
        }
    }
    if (idx == tickets.size()) {
        cout << "Record not found.\n";
        return false;
    }

    if (!confirmTicketDeletion()) return false;

    Notification deletionNotification(
        tickets[idx].getOwnerId(),
        tickets[idx].getId(),
        "Ticket was deleted by administrator",
        getCurrentLocalDate()
    );

    TicketService service(database);
    TicketProxy proxy(currentUser, service);
    if (!proxy.deleteTicket(tickets, id)) {
        cout << "Error saving tickets.txt\n";
        return false;
    }

    notifications.push_back(deletionNotification);
    database.saveNotifications(notifications);

    cout << "Deleted.\n";
    return true;
}

static bool changeTicketCategoryAsAdminForTicket(Ticket& ticket, const User& currentUser, const vector<string>& categories, CategoryFactory& categoryFactory, TextDatabaseFacade& database, vector<Ticket>& tickets, vector<Notification>& notifications) {
    cout << "Current category: " << (ticket.getCategory().empty() ? string("default") : ticket.getCategory()) << "\n\n";
    int idx = chooseCategoryIndexWithDetails(categories, categoryFactory, "Choose new category:");
    if (idx < 0) {
        cout << "Canceled.\n";
        return false;
    }

    TicketService service(database);
    TicketProxy proxy(currentUser, service);
    NotificationCenter notificationCenter(notifications);
    ticket.attachObserver(&notificationCenter);
    ticket.setObserverAction("Category changed to '" + categories[static_cast<size_t>(idx)] + "'");
    if (!proxy.changeCategory(tickets, ticket.getId(), categoryFactory.getCategory(categories[static_cast<size_t>(idx)]))) {
        ticket.setObserverAction("");
        ticket.clearObservers();
        cout << "Action is not allowed for the current ticket status.\n";
        return false;
    }
    ticket.clearObservers();
    database.saveNotifications(notifications);

    cout << "Category updated.\n";
    return true;
}

static void adminTicketDetailsMenu(vector<Ticket>& tickets, const UserStorage& users, const vector<string>& categories, vector<Notification>& notifications, CategoryFactory& categoryFactory, TextDatabaseFacade& database, const User& currentUser, int ticketId, const UIFactory& uiFactory) {
    while (true) {
        Ticket* ticket = findTicketById(tickets, ticketId);
        if (!ticket) {
            cout << "Record not found.\n";
            pause();
            return;
        }

        clearScreen();
        cout << "=== Record Details ===\n\n";
        std::unique_ptr<ITicketPrinter> ticketPrinter = uiFactory.createTicketPrinter();
        printTicket(*ticket, *ticketPrinter, users);

        std::unique_ptr<TicketMenu> ticketMenu = uiFactory.createTicketMenu();
        ticketMenu->show();

        char c = readSingleCharChoice("Your choice: ");
        if (c == '0') return;

        clearScreen();
        if (c == '1') {
            adminChangeStatusForTicket(*ticket, currentUser, database, tickets, notifications);
            pause();
        } else if (c == '2') {
            adminWriteResponseForTicket(*ticket, currentUser, database, tickets, notifications);
            pause();
        } else if (c == '3') {
            if (adminDeleteTicketById(tickets, currentUser, ticketId, database, notifications)) {
                pause();
                return;
            }
            pause();
        } else if (c == '4') {
            changeTicketCategoryAsAdminForTicket(*ticket, currentUser, categories, categoryFactory, database, tickets, notifications);
            pause();
        } else {
            cout << "Invalid choice.\n";
            pause();
        }
    }
}

static void adminBrowseTickets(vector<Ticket>& tickets, const UserStorage& users, const vector<string>& categories, vector<Notification>& notifications, CategoryFactory& categoryFactory, TextDatabaseFacade& database, const User& currentUser, const UIFactory& uiFactory) {
    const size_t pageSize = 6;
    size_t page = 0;
    std::unique_ptr<TicketListStrategy> strategy(new SortByIdStrategy());

    while (true) {
        vector<int> visibleTicketIds = strategy->buildTicketIds(tickets);

        clearScreen();
        cout << "=== All Records ===\n\n";

        if (visibleTicketIds.empty()) {
            cout << "No records.\n\n";
            cout << "4) Change view\n";
            cout << "0) Back\n";
            char emptyChoice = readSingleCharChoice("Your choice: ");
            if (emptyChoice == '0') return;
            if (emptyChoice == '4') {
                clearScreen();
                cout << "=== Choose strategy ===\n\n";
                cout << "1) Sort by ID\n";
                cout << "2) Sort by date\n";
                cout << "3) Sort by status\n";
                cout << "4) Filter by ID\n";
                cout << "0) Cancel\n";
                char strategyChoice = readSingleCharChoice("Your choice: ");
                if (strategyChoice == '1') strategy.reset(new SortByIdStrategy());
                else if (strategyChoice == '2') strategy.reset(new SortByDateStrategy());
                else if (strategyChoice == '3') strategy.reset(new SortByStatusStrategy());
                else if (strategyChoice == '4') strategy.reset(new FilterByIdStrategy(readInt("Enter ticket ID: ")));
                continue;
            }
            cout << "Invalid choice.\n";
            pause();
            continue;
        }

        size_t totalPages = (visibleTicketIds.size() + pageSize - 1) / pageSize;
        if (page >= totalPages) page = totalPages - 1;

        size_t start = page * pageSize;
        size_t end = std::min(start + pageSize, visibleTicketIds.size());
        cout << "Page " << (page + 1) << " of " << totalPages << "\n\n";
        for (size_t i = start; i < end; i++) {
            Ticket* ticket = findTicketById(tickets, visibleTicketIds[i]);
            if (!ticket) continue;
            cout << "ID: " << ticket->getId()
                 << " | Status: " << ticket->getStatus()
                 << " | Name: " << ticket->getName()
                 << " | Type: " << ticket->getType()
                 << " | Category: " << ticket->getCategory()
                 << " | Text: " << makeShortPreview(ticket->getText(), 15) << "\n";
        }

        cout << "\n1) Open record by ID\n";
        if (page + 1 < totalPages) cout << "2) Next page\n";
        if (page > 0) cout << "3) Previous page\n";
        cout << "4) Change view\n";
        cout << "0) Back\n";

        char c = readSingleCharChoice("Your choice: ");
        if (c == '0') return;
        if (c == '1') {
            int id = readInt("Enter record ID: ");
            if (!findTicketById(tickets, id)) {
                showInvalidTicketIdMessage();
                continue;
            }
            adminTicketDetailsMenu(tickets, users, categories, notifications, categoryFactory, database, currentUser, id, uiFactory);
            continue;
        }
        if (c == '2') {
            if (page + 1 < totalPages) page++;
            else {
                cout << "No next page.\n";
                pause();
            }
            continue;
        }
        if (c == '3') {
            if (page > 0) page--;
            else {
                cout << "No previous page.\n";
                pause();
            }
            continue;
        }
        if (c == '4') {
            clearScreen();
            cout << "=== Choose strategy ===\n\n";
            cout << "1) Sort by ID\n";
            cout << "2) Sort by date\n";
            cout << "3) Sort by status\n";
            cout << "4) Filter by ID\n";
            cout << "0) Cancel\n";
            char strategyChoice = readSingleCharChoice("Your choice: ");
            if (strategyChoice == '1') strategy.reset(new SortByIdStrategy());
            else if (strategyChoice == '2') strategy.reset(new SortByDateStrategy());
            else if (strategyChoice == '3') strategy.reset(new SortByStatusStrategy());
            else if (strategyChoice == '4') strategy.reset(new FilterByIdStrategy(readInt("Enter ticket ID: ")));
            page = 0;
            continue;
        }

        cout << "Invalid choice.\n";
        pause();
    }
}

static bool editOwnTicketTextForTicket(Ticket& ticket, const User& currentUser, TextDatabaseFacade& database, vector<Ticket>& tickets) {
    cout << "Current text: " << ticket.getText() << "\n";
    string newText = readLine("New text: ");
    TicketService service(database);
    TicketProxy proxy(currentUser, service);
    if (!proxy.editText(tickets, ticket.getId(), newText)) {
        cout << "Error saving tickets.txt\n";
        return false;
    }

    cout << "Updated.\n";
    return true;
}

static bool deleteOwnTicketById(vector<Ticket>& tickets, const User& currentUser, int id, TextDatabaseFacade& database) {
    size_t idx = tickets.size();
    for (size_t i = 0; i < tickets.size(); i++) {
        if (tickets[i].getId() == id) {
            idx = i;
            break;
        }
    }
    if (idx == tickets.size()) {
        cout << "Record not found.\n";
        return false;
    }
    if (!confirmTicketDeletion()) return false;

    TicketService service(database);
    TicketProxy proxy(currentUser, service);
    if (!proxy.deleteTicket(tickets, id)) {
        cout << "Error saving tickets.txt\n";
        return false;
    }

    cout << "Deleted.\n";
    return true;
}

static bool changeTicketCategoryAsUserForTicket(Ticket& ticket, const User& currentUser, const vector<string>& categories, CategoryFactory& categoryFactory, TextDatabaseFacade& database, vector<Ticket>& tickets) {
    cout << "Current category: " << (ticket.getCategory().empty() ? string("default") : ticket.getCategory()) << "\n\n";
    int idx = chooseCategoryIndexWithDetails(categories, categoryFactory, "Choose new category:");
    if (idx < 0) {
        cout << "Canceled.\n";
        return false;
    }
    TicketService service(database);
    TicketProxy proxy(currentUser, service);
    if (!proxy.changeCategory(tickets, ticket.getId(), categoryFactory.getCategory(categories[static_cast<size_t>(idx)]))) {
        cout << "Error saving tickets.txt\n";
        return false;
    }

    cout << "Category updated.\n";
    return true;
}

static void userTicketDetailsMenu(vector<Ticket>& tickets, const UserStorage& users, const vector<string>& categories, CategoryFactory& categoryFactory, TextDatabaseFacade& database, const User& currentUser, int ticketId, const UIFactory& uiFactory) {
    while (true) {
        Ticket* ticket = findTicketById(tickets, ticketId);
        if (!ticket || ticket->getOwnerId() != currentUser.getId()) {
            cout << "Record not found.\n";
            pause();
            return;
        }

        clearScreen();
        cout << "=== Record Details ===\n\n";
        std::unique_ptr<ITicketPrinter> ticketPrinter = uiFactory.createTicketPrinter();
        printTicket(*ticket, *ticketPrinter, users);

        std::unique_ptr<TicketMenu> ticketMenu = uiFactory.createTicketMenu();
        ticketMenu->show();

        char c = readSingleCharChoice("Your choice: ");
        if (c == '0') return;

        clearScreen();
        if (c == '1') {
            editOwnTicketTextForTicket(*ticket, currentUser, database, tickets);
            pause();
        } else if (c == '2') {
            if (deleteOwnTicketById(tickets, currentUser, ticketId, database)) {
                pause();
                return;
            }
            pause();
        } else if (c == '3') {
            changeTicketCategoryAsUserForTicket(*ticket, currentUser, categories, categoryFactory, database, tickets);
            pause();
        } else {
            cout << "Invalid choice.\n";
            pause();
        }
    }
}

static void userBrowseTickets(vector<Ticket>& tickets, const UserStorage& users, const vector<string>& categories, CategoryFactory& categoryFactory, TextDatabaseFacade& database, const User& currentUser, const UIFactory& uiFactory) {
    const size_t pageSize = 6;
    size_t page = 0;
    vector<int> ownTicketIds;

    while (true) {
        ownTicketIds.clear();
        for (size_t i = 0; i < tickets.size(); i++) {
            if (tickets[i].getOwnerId() == currentUser.getId()) ownTicketIds.push_back(tickets[i].getId());
        }

        clearScreen();
        cout << "=== My Records ===\n\n";

        if (ownTicketIds.empty()) {
            cout << "You have no appeals/petitions yet.\n\n";
            cout << "0) Back\n";
            char emptyChoice = readSingleCharChoice("Your choice: ");
            if (emptyChoice == '0') return;
            cout << "Invalid choice.\n";
            pause();
            continue;
        }

        size_t totalPages = (ownTicketIds.size() + pageSize - 1) / pageSize;
        if (page >= totalPages) page = totalPages - 1;

        size_t start = page * pageSize;
        size_t end = std::min(start + pageSize, ownTicketIds.size());
        cout << "Page " << (page + 1) << " of " << totalPages << "\n\n";
        for (size_t i = start; i < end; i++) {
            Ticket* ticket = findTicketById(tickets, ownTicketIds[i]);
            if (!ticket) continue;
            cout << "ID: " << ticket->getId()
                 << " | Status: " << ticket->getStatus()
                 << " | Name: " << ticket->getName()
                 << " | Type: " << ticket->getType()
                 << " | Text: " << makeShortPreview(ticket->getText(), 15) << "\n";
        }

        cout << "\n1) Open record by ID\n";
        if (page + 1 < totalPages) cout << "2) Next page\n";
        if (page > 0) cout << "3) Previous page\n";
        cout << "0) Back\n";

        char c = readSingleCharChoice("Your choice: ");
        if (c == '0') return;
        if (c == '1') {
            int id = readInt("Enter record ID: ");
            Ticket* ticket = findTicketById(tickets, id);
            if (!ticket || ticket->getOwnerId() != currentUser.getId()) {
                showInvalidTicketIdMessage();
                continue;
            }
            userTicketDetailsMenu(tickets, users, categories, categoryFactory, database, currentUser, id, uiFactory);
            continue;
        }
        if (c == '2') {
            if (page + 1 < totalPages) page++;
            else {
                cout << "No next page.\n";
                pause();
            }
            continue;
        }
        if (c == '3') {
            if (page > 0) page--;
            else {
                cout << "No previous page.\n";
                pause();
            }
            continue;
        }

        cout << "Invalid choice.\n";
        pause();
    }
}

static void userNotificationsMenu(const vector<Notification>& notifications, const User& currentUser) {
    const size_t pageSize = 6;
    size_t page = 0;
    vector<Notification> myNotifications;

    for (size_t i = 0; i < notifications.size(); i++) {
        if (notifications[i].getUserId() == currentUser.getId()) {
            myNotifications.push_back(notifications[i]);
        }
    }

    std::sort(myNotifications.begin(), myNotifications.end(), [](const Notification& a, const Notification& b) {
        return a.getCreatedAt() > b.getCreatedAt();
    });

    while (true) {
        clearScreen();
        cout << "=== Notifications ===\n\n";

        if (myNotifications.empty()) {
            cout << "You have no notifications.\n\n";
            cout << "0) Back\n";
            char emptyChoice = readSingleCharChoice("Your choice: ");
            if (emptyChoice == '0') return;
            cout << "Invalid choice.\n";
            pause();
            continue;
        }

        size_t totalPages = (myNotifications.size() + pageSize - 1) / pageSize;
        if (page >= totalPages) page = totalPages - 1;

        size_t start = page * pageSize;
        size_t end = std::min(start + pageSize, myNotifications.size());
        cout << "Page " << (page + 1) << " of " << totalPages << "\n\n";
        for (size_t i = start; i < end; i++) {
            cout << "Ticket ID: " << myNotifications[i].getTicketId()
                 << " | Date: " << myNotifications[i].getCreatedAt()
                 << " | Action: " << myNotifications[i].getMessage() << "\n";
        }

        if (page + 1 < totalPages) cout << "1) Next page\n";
        if (page > 0) cout << "2) Previous page\n";
        cout << "0) Back\n";

        char c = readSingleCharChoice("Your choice: ");
        if (c == '0') return;
        if (c == '1') {
            if (page + 1 < totalPages) page++;
            else {
                cout << "No next page.\n";
                pause();
            }
            continue;
        }
        if (c == '2') {
            if (page > 0) page--;
            else {
                cout << "No previous page.\n";
                pause();
            }
            continue;
        }

        cout << "Invalid choice.\n";
        pause();
    }
}

static bool generateSystemReport(const UserStorage& users, const vector<Ticket>& tickets) {
    ReportVisitor visitor;
    for (size_t i = 0; i < users.size(); i++) {
        users[i]->accept(visitor);
    }
    for (size_t i = 0; i < tickets.size(); i++) {
        tickets[i].accept(visitor);
    }

    const string reportsDir = "reports";
    string reportPath = reportsDir + "/report_" + getCurrentLocalTimestampForFile() + ".txt";

    std::ofstream out(reportPath.c_str(), std::ios::trunc);
    if (!out.is_open()) return false;
    out << visitor.buildReport();
    return true;
}

static void createTicket(vector<Ticket>& tickets, const User& currentUser, const vector<string>& categories, CategoryFactory& categoryFactory, TextDatabaseFacade& database) {
    clearScreen();
    cout << "Creating a record\n";
    cout << "1) ticket (appeal)\n";
    cout << "2) appeal (petition)\n";
    char choice = readSingleCharChoice("Choose type: ");
    if (choice != '1' && choice != '2') {
        cout << "Invalid choice.\n";
        return;
    }
    string type = (choice == '2') ? "appeal" : "ticket";

    string name;
    while (true) {
        name = trim(readLine("Enter record name (title): "));
        if (!name.empty()) break;
        cout << "Record name cannot be empty. Please enter at least something.\n";
    }

    clearScreen();
    int catIdx = chooseCategoryIndexWithDetails(categories, categoryFactory, "Choose category:");
    if (catIdx < 0) {
        cout << "Canceled.\n";
        return;
    }
    string category = categories[static_cast<size_t>(catIdx)];

    string text;
    while (true) {
        text = trim(readLine("Enter text: "));
        if (!text.empty()) break;
        cout << "Record text cannot be empty. Please enter at least something.\n";
    }
    string date = getCurrentLocalDate();

    Ticket t;
    t.setId(nextTicketId(tickets));
    t.setOwnerId(currentUser.getId());
    t.setType(type);
    t.setState(std::unique_ptr<ITicketState>(new NewState()));
    t.setName(name);
    t.setCategory(categoryFactory.getCategory(category));
    t.setInternalText(text);
    t.setInternalResponse("");
    t.setPublishDate(date);

    tickets.push_back(std::move(t));
    if (!database.saveTickets(tickets)) {
        cout << "Error saving tickets.txt\n";
    } else {
        cout << "Record created with ID " << t.getId() << ". Status: New \n";
    }
}

struct RegistrationValidationData {
    string phone;
    string password;
    UserStorage& users;
};

class RegistrationValidationHandler {
protected:
    RegistrationValidationHandler* next = nullptr;

public:
    virtual ~RegistrationValidationHandler() {}

    RegistrationValidationHandler* setNext(RegistrationValidationHandler* nextHandler) {
        next = nextHandler;
        return nextHandler;
    }

    virtual bool handle(const RegistrationValidationData& data) const {
        if (!next) return true;
        return next->handle(data);
    }
};

class PhoneFormatHandler : public RegistrationValidationHandler {
public:
    bool handle(const RegistrationValidationData& data) const override {
        if (!isValidUaPhone10(data.phone)) {
            cout << "Invalid phone. It must be exactly 10 digits and start with 0.\n";
            return false;
        }
        return RegistrationValidationHandler::handle(data);
    }
};

class PasswordStrengthHandler : public RegistrationValidationHandler {
public:
    bool handle(const RegistrationValidationData& data) const override {
        if (!isValidPassword(data.password)) {
            cout << "Invalid password. It must be at least 8 characters long.\n";
            return false;
        }
        return RegistrationValidationHandler::handle(data);
    }
};

class UserExistsInDatabaseHandler : public RegistrationValidationHandler {
public:
    bool handle(const RegistrationValidationData& data) const override {
        if (findUserByPhone(data.users, data.phone)) {
            cout << "User with this phone already exists.\n";
            return false;
        }
        return RegistrationValidationHandler::handle(data);
    }
};

static User* registerUser(UserStorage& users, const string& usersPath) {
    clearScreen();
    cout << "Registration\n";
    string phone;
    string pass;

    PhoneFormatHandler phoneHandler;
    UserExistsInDatabaseHandler userExistsHandler;
    PasswordStrengthHandler passwordHandler;
    phoneHandler.setNext(&userExistsHandler);

    while (true) {
        phone = trim(readLine("Phone (10 digits, e.g. 0XXXXXXXXX): "));
        RegistrationValidationData phoneValidationData = { phone, "", users };
        if (!phoneHandler.handle(phoneValidationData)) continue;
        break;
    }

    while (true) {
        pass = readLine("Password (at least 8 characters long): ");
        RegistrationValidationData passwordValidationData = { phone, pass, users };
        if (!passwordHandler.handle(passwordValidationData)) continue;
        break;
    }

    string name;
    while (true) {
        name = readLine("Full name: ");
        if (!isValidFullName(name)) {
            cout << "Invalid full name. It must be longer than 3 characters.\n";
            continue;
        }
        name = trim(name);
        break;
    }

    UserPtr user = createUser("User");
    user->setId(nextUserId(users));
    user->setPhone(phone);
    user->setFullName(name);
    user->setPassword(pass);
    users.push_back(std::move(user));

    if (!saveUsers(usersPath, users)) {
        cout << "Error saving users.txt\n";
        users.pop_back();
        return nullptr;
    }
    cout << "Registration successful. Your ID: " << users.back()->getId() << "\n";
    return users.back().get();
}

static User* login(UserStorage& users) {
    clearScreen();
    cout << "Login\n";
    string phone = trim(readLine("Phone (10 digits): "));
    if (!isValidUaPhone10(phone)) {
        cout << "Invalid phone. It must be exactly 10 digits and start with 0.\n";
        return nullptr;
    }

    string pass = readLine("Password: ");
    if (!isValidPassword(pass)) {
        cout << "Invalid password format.\n";
        return nullptr;
    }
    User* u = findUserByPhone(users, phone);
    if (!u || u->getPassword() != pass) {
        cout << "Invalid phone or password.\n";
        return nullptr;
    }
    cout << "Welcome, " << u->getFullName() << "! Role: " << u->getRole() << "\n";
    return u;
}

static void runAuthorizedSession(UserStorage& users, vector<Ticket>& tickets, vector<string>& categories, vector<Notification>& notifications, CategoryFactory& categoryFactory, TextDatabaseFacade& database, User& currentUser, const string& usersPath, const string& ticketsPath, const string& categoriesPath) {
    std::unique_ptr<UIFactory> uiFactory = createUIFactory(currentUser);
    if (currentUser.isAdmin()) {
        adminMenu(users, tickets, categories, notifications, categoryFactory, database, currentUser, usersPath, ticketsPath, categoriesPath, *uiFactory);
        return;
    }
    userMenu(users, tickets, categories, notifications, categoryFactory, database, currentUser, usersPath, *uiFactory);
}

static void userMenu(UserStorage& users, vector<Ticket>& tickets, vector<string>& categories, vector<Notification>& notifications, CategoryFactory& categoryFactory, TextDatabaseFacade& database, User& currentUser, const string& usersPath, const UIFactory& uiFactory) {
    while (true) {
        clearScreen();
        std::unique_ptr<MainMenu> mainMenu = uiFactory.createMainMenu();
        mainMenu->show();
        char c = readSingleCharChoice("Your choice: ");
        if (c == '\0' || c < '0' || c > '9') {
            cout << "Invalid choice.\n";
            pause();
            continue;
        }
        switch (c) {
            case '1':
                createTicket(tickets, currentUser, categories, categoryFactory, database);
                pause();
                break;
            case '2':
                userBrowseTickets(tickets, users, categories, categoryFactory, database, currentUser, uiFactory);
                break;
            case '3':
                myDataMenu(users, currentUser, usersPath);
                break;
            case '4':
                userNotificationsMenu(notifications, currentUser);
                break;
            case '0':
                return;
            default:
                cout << "Invalid choice.\n";
                pause();
                break;
        }
    }
}

static void adminMenu(UserStorage& users, vector<Ticket>& tickets, vector<string>& categories, vector<Notification>& notifications, CategoryFactory& categoryFactory, TextDatabaseFacade& database, User& currentUser, const string& usersPath, const string& ticketsPath, const string& categoriesPath, const UIFactory& uiFactory) {
    while (true) {
        clearScreen();
        std::unique_ptr<MainMenu> mainMenu = uiFactory.createMainMenu();
        mainMenu->show();
        char c = readSingleCharChoice("Your choice: ");
        if (c == '\0' || c < '0' || c > '9') {
            cout << "Invalid choice.\n";
            pause();
            continue;
        }
        switch (c) {
            case '1':
                adminBrowseTickets(tickets, users, categories, notifications, categoryFactory, database, currentUser, uiFactory);
                break;
            case '2':
                myDataMenu(users, currentUser, usersPath);
                break;
            case '3':
                adminManageCategories(categories, tickets, categoryFactory, categoriesPath, ticketsPath);
                break;
            case '4':
                if (!generateSystemReport(users, tickets)) {
                    cout << "Failed to generate report.\n";
                } else {
                    cout << "Report saved to reports folder.\n";
                }
                pause();
                break;
            case '0':
                return;
            default:
                cout << "Invalid choice.\n";
                pause();
                break;
        }
    }
}

int main() {
//    system("chcp 1251 > nul");

//    setlocale(LC_ALL, "");

    const string usersPath = "users.txt";
    const string ticketsPath = "tickets.txt";
    const string categoriesPath = "categories.txt";
    const string notificationsPath = "notifications.txt";

    UserStorage users;
    vector<Ticket> tickets;
    vector<string> categories;
    vector<Notification> notifications;
    CategoryFactory categoryFactory;
    TextDatabaseFacade database(usersPath, ticketsPath, categoriesPath, notificationsPath, categoryFactory);

    if (!database.loadUsers(users)) {
        cout << "Failed to load users.txt\n";
        return 1;
    }
    if (!database.loadTickets(tickets)) {
        cout << "Failed to load tickets.txt\n";
        return 2;
    }
    if (!database.loadCategories(categories)) {
        cout << "Failed to load categories.txt\n";
        return 3;
    }
    if (!database.loadNotifications(notifications)) {
        cout << "Failed to load notifications.txt\n";
        return 4;
    }
    // Ensure at least default category is persisted
    database.saveCategories(categories);
    ensureDefaultAdmin(users, usersPath); // to always have an admin

    Menu mainMenu("Ticket and Appeal Management System");

    mainMenu.add(std::shared_ptr<IMenuComponent>(new MenuAction("Registration", [&]() {
        User* u = registerUser(users, usersPath);
        if (u) {
            runAuthorizedSession(users, tickets, categories, notifications, categoryFactory, database, *u, usersPath, ticketsPath, categoriesPath);
        } else {
            pause();
        }
    })));

    mainMenu.add(std::shared_ptr<IMenuComponent>(new MenuAction("Login", [&]() {
        User* u = login(users);
        if (u) {
            runAuthorizedSession(users, tickets, categories, notifications, categoryFactory, database, *u, usersPath, ticketsPath, categoriesPath);
        } else {
            pause();
        }
    })));

    mainMenu.execute();

    cout << "Goodbye!\n";
    return 0;
}
