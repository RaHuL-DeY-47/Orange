#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <cstdlib>
#include <filesystem>
#include <windows.h>
#include <bcrypt.h>

// THIS IS ORANGE 🍊 A SMALL SOCIAL MEDIA

struct Account {
    std::string name;
    int age;
    std::string gender;
    std::string email;
    std::string salt;
    std::string passwordHash;
};
const int ITERATIONS = 300000;
void accountinfo(std::string name, int age,
                 std::string gender, std::string email,
                 char temp);
void post(char temp);
void friends(char temp, std::string& temp3,
             std::string& temp5);
void message(char temp, std::string& temp3,
             std::string& temp5);
void ticTacToe();
void drawBoard(char* spaces);
void playerMove(char* spaces, char player);
void computerMove(char* spaces, char computer);
bool checkWinner(char* spaces, char player, char computer);
bool checkTie(char* spaces);
std::string getDataPath();
std::string toHex(const std::vector<unsigned char>& data);
std::vector<unsigned char> fromHex(const std::string& hex);
std::string createSalt();
std::string hashPassword(
    const std::string& password,
    const std::string& saltHex
);
bool sameHash(const std::string& a, const std::string& b);
std::vector<Account> loadAccounts();
bool saveAccounts(const std::vector<Account>& accounts);
bool registerAccount(std::vector<Account>& accounts);
bool loginAccount(
    const std::vector<Account>& accounts,
    Account& current
);
std::string getDataPath(){
    const char* appdata = std::getenv("APPDATA");
    if (appdata == nullptr) {
        return "";
    }
    std::filesystem::path folder =
        std::filesystem::path(appdata) / "Orange";
    std::filesystem::create_directories(folder);
    return (folder / "accounts.txt").string();
}
std::string toHex(const std::vector<unsigned char>& data){
    std::ostringstream result;
    for (unsigned char byte : data) {
               result << std::hex << std::setw(2)
               << std::setfill('0') << (int)byte;
    }
    return result.str();
}
std::vector<unsigned char> fromHex(const std::string& hex){
    std::vector<unsigned char> result;
    for (size_t i = 0; i + 1 < hex.size(); i += 2) {
        result.push_back(
            static_cast<unsigned char>(
                std::stoul(hex.substr(i, 2), nullptr, 16)
            )
        );
    }
    return result;
}
std::string createSalt() {
    std::vector<unsigned char> salt(16);
    if (!BCRYPT_SUCCESS(BCryptGenRandom(
        nullptr,
        salt.data(),
        static_cast<ULONG>(salt.size()),
        BCRYPT_USE_SYSTEM_PREFERRED_RNG
    ))){
        return "";
    }
    return toHex(salt);
}
std::string hashPassword(const std::string& password, const std::string& saltHex){
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(
        &algorithm,
        BCRYPT_SHA256_ALGORITHM,
        nullptr,
        BCRYPT_ALG_HANDLE_HMAC_FLAG
    ))){
        return "";
    }
    auto salt = fromHex(saltHex);
    std::vector<unsigned char> hash(32);
    NTSTATUS status = BCryptDeriveKeyPBKDF2(
        algorithm,
        reinterpret_cast<PUCHAR>(
            const_cast<char*>(password.data())
        ),
        static_cast<ULONG>(password.size()),
        salt.data(),
        static_cast<ULONG>(salt.size()),
        ITERATIONS,
        hash.data(),
        static_cast<ULONG>(hash.size()),
        0
    );
    BCryptCloseAlgorithmProvider(algorithm, 0);
    if (!BCRYPT_SUCCESS(status)) {
        return "";
    }
    return toHex(hash);
}
bool sameHash(const std::string& a, const std::string& b){
    if (a.size() != b.size()) {
        return false;
    }
    unsigned char difference = 0;
    for (size_t i = 0; i < a.size(); i++) {
        difference |= static_cast<unsigned char>(a[i] ^ b[i]);
    }
    return difference == 0;
}
std::vector<Account> loadAccounts() {
    std::vector<Account> accounts;
    std::string path = getDataPath();
    if (path.empty()) {
        return accounts;
    }
    std::ifstream file(path);
    Account account;
    while (file >> std::quoted(account.name)
                >> account.age
                >> std::quoted(account.gender)
                >> std::quoted(account.email)
                >> account.salt
                >> account.passwordHash) {
        accounts.push_back(account);
    }
    return accounts;
}
bool saveAccounts(const std::vector<Account>& accounts){
    std::string path = getDataPath();
    if (path.empty()){
        return false;
    }
    std::ofstream file(path, std::ios::trunc);
    if (!file){
        return false;
    }
    for (const Account& account : accounts){
        file << std::quoted(account.name) << ' '
             << account.age << ' '
             << std::quoted(account.gender) << ' '
             << std::quoted(account.email) << ' '
             << account.salt << ' '
             << account.passwordHash << '\n';
    }
    return file.good();
}
bool registerAccount(std::vector<Account>& accounts){
    Account account;
    std::string password;
    std::cout << "\n***** ACCOUNT CREATION *****\n";
    std::cout << "Write Your Name: ";
    std::getline(std::cin >> std::ws, account.name);
    std::cout << "Enter Your Age: ";
    if (!(std::cin >> account.age) || account.age < 1) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "Invalid age.\n";
        return false;
    }
    std::cout << "What's Your Gender? ";
    std::cin >> account.gender;
    std::cout << "Enter Your Email: ";
    std::cin >> account.email;
    for (const Account& existing : accounts) {
        if (existing.email == account.email) {
            std::cout << "This email already has an account.\n";
            return false;
        }
    }
    std::cout << "Set Your Password: ";
    std::cin >> password;
    account.salt = createSalt();
    if (account.salt.empty()){
        std::cout << "Could not generate password salt.\n";
        return false;
    }
    account.passwordHash = hashPassword(password, account.salt);
    if (account.passwordHash.empty()){
        std::cout << "Password processing failed.\n";
        return false;
    }
    accounts.push_back(account);
    if (!saveAccounts(accounts)) {
        accounts.pop_back();
        std::cout << "Could not save account.\n";
        return false;
    }
    std::cout << "\nAccount Successfully Created!\n";
    return true;
}
bool loginAccount(const std::vector<Account>& accounts, Account& current){
    std::string email;
    std::string password;
    std::cout << "\n***** ORANGE LOGIN *****\n";
    std::cout << "Enter Your Email: ";
    std::cin >> email;
    std::cout << "Enter Your Password: ";
    std::cin >> password;
    for (const Account& account : accounts){
        if (account.email == email){
            std::string enteredHash = hashPassword(password, account.salt);
            if (!enteredHash.empty() &&
                sameHash(enteredHash, account.passwordHash)) {
                current = account;
                std::cout << "\nLogin Successful!\n";
                return true;
            }
        }
    }
    std::cout << "\nIncorrect Email or Password.\n";
    return false;
}
int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    std::vector<Account> accounts = loadAccounts();
    Account current;
    if (accounts.empty()) {
        std::cout << "***** ORANGE *****\n";
        std::cout << "No Accounts Found!\n";
        std::cout << "Create Your First Account.\n";
        if (!registerAccount(accounts)) {
            return 1;
        }
        current = accounts.back();
    }
    else {
        char choice;
        std::cout << "\n***** ORANGE *****\n";
        std::cout << "1. Login\n";
        std::cout << "2. Create Account\n";
        std::cout << "Choose: ";
        std::cin >> choice;
        if (choice == '1'){
            if (!loginAccount(accounts, current)) {
                return 1;
            }
        }
        else if (choice == '2'){
            if (!registerAccount(accounts)) {
                return 1;
            }
            current = accounts.back();
        }
        else {
            std::cout << "Invalid Option.\n";
            return 1;
        }
    }
    std::string name = current.name;
    int age = current.age;
    std::string gender = current.gender;
    std::string email = current.email;
    char temp = '\0';
    std::string temp3;
    std::string temp5;
    std::cout << "\n***** ORANGE *****\n";
    std::cout << "WELCOME TO ORANGE (-_-) " << name << "!\n";
    while (temp != 'q'){
        std::cout << "\nWhat You Want To Do?\n";
        std::cout << "a = Account Info |p = Post Your Thoughts |f = Friends |m = Message |g = Game (Tic-Tac-Toe) |q = Quit\n";
        std::cin >> temp;
        if (temp == 'a'){
            accountinfo(name, age, gender, email, temp);
            std::cout << "_______________________\n";
        }
        else if (temp == 'p'){
            post(temp);
            std::cout << "_______________________\n";
        }
        else if (temp == 'f'){
            friends(temp, temp3, temp5);
            std::cout << "_______________________\n";
        }
        else if (temp == 'm'){
            message(temp, temp3, temp5);
            std::cout << "_______________________\n";
        }
        else if (temp == 'g'){
            ticTacToe();
            std::cout << "_______________________\n";
        }
        else if (temp == 'q'){
            std::cout << "Goodbye " << name << "\n";
            std::cout << "_______________________\n";
        }
        else {
            std::cout << "INVALID OPTION\n";
            std::cout << "_______________________\n";
        }
    }
    std::cout << "Version- 1.4 © RAHUL DEY 2026\n";
    return 0;
}
void accountinfo(std::string name, int age, std::string gender, std::string email, char temp){
    if (temp == 'a'){
        std::cout << "NAME- " << name << '\n';
        std::cout << "AGE- " << age << '\n';
        std::cout << "GENDER- " << gender << '\n';
        std::cout << "E-MAIL- " << email << '\n';
        std::cout << "PASSWORD- ***********\n";
    }
}
void post(char temp){
    std::string temp2;
    if (temp == 'p'){
        std::cout << "Write Here-\n";
        std::cin.ignore(1000, '\n');
        std::getline(std::cin, temp2);
        std::cout << "_______________________\n";
        std::cout << "Your Post Is Done!\n";
        std::cout << temp2 << '\n';
    }
}
void friends(char temp, std::string& temp3, std::string& temp5){
    char temp4;
    std::cout << "Type Your Friend Username:\n";
    std::cin >> temp3;
    std::cout << "_______________________\n";
    std::cout << "Your Current Friends Are:\n";
    std::cout << "Rahul Dey (OWNER), " << temp3 << '\n';
    std::cout << "_______________________\n";
    std::cout << "Add More Friends? Type m. "
              << "Type o for Orange Main Page.\n";
    std::cin >> temp4;
    if (temp4 == 'm'){
        std::cout << "Type Username:\n";
        std::cin >> temp5;
        std::cout << "Rahul Dey (OWNER), "
                  << temp3 << ", " << temp5 << '\n';
    }
}
void message(char temp, std::string& temp3, std::string& temp5){
    std::string temp6;
    std::string temp7;
    std::cout << "Type Your Friend's Username:\n";
    std::cin >> temp6;
    if (temp6 == temp3){
        std::cout << "Hey " << temp3 << '\n';
        std::cin.ignore(1000, '\n');
        std::getline(std::cin, temp7);

        std::cout << "Here Is Your Message: "
                  << temp7 << '\n';
    }
    else if (temp6 == temp5) {
        std::cout << "Hey " << temp5 << '\n';
        std::cin.ignore(1000, '\n');
        std::getline(std::cin, temp7);
        std::cout << "Here Is Your Message: "
                  << temp7 << '\n';
    }
    else {
        std::cout << "Username Isn't In Your Friend List\n";
    }
}
void ticTacToe() {
    char spaces[9] = {
        ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '
    };
    char player = 'X';
    char computer = 'O';
    bool running = true;
    std::cout << "\n***** TIC-TAC-TOE *****\n";
    drawBoard(spaces);
    while (running){
        playerMove(spaces, player);
        drawBoard(spaces);
        if (checkWinner(spaces, player, computer)){
            running = false;
            break;
        }
        else if (checkTie(spaces)){
            running = false;
            break;
        }
        computerMove(spaces, computer);
        drawBoard(spaces);
        if (checkWinner(spaces, player, computer)) {
            running = false;
            break;
        }
        else if (checkTie(spaces)) {
            running = false;
            break;
        }
    }
    std::cout << "Thanks For Playing Tic-Tac-Toe!\n";
}
void drawBoard(char* spaces){
    std::cout << '\n';
    std::cout << "     |     |     \n";
    std::cout << "  " << spaces[0]
              << "  |  " << spaces[1]
              << "  |  " << spaces[2] << "  \n";

    std::cout << "_____|_____|_____\n";

    std::cout << "     |     |     \n";

    std::cout << "  " << spaces[3]
              << "  |  " << spaces[4]
              << "  |  " << spaces[5] << "  \n";

    std::cout << "_____|_____|_____\n";

    std::cout << "     |     |     \n";

    std::cout << "  " << spaces[6]
              << "  |  " << spaces[7]
              << "  |  " << spaces[8] << "  \n";

    std::cout << "     |     |     \n";

    std::cout << '\n';
}
void playerMove(char* spaces, char player){
    int number;
    while (true){
        std::cout << "Enter a spot (1-9): ";
        if (!(std::cin >> number)){
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << "Enter a valid number!\n";
            continue;
        }
        if(number < 1 || number > 9){
            std::cout << "Invalid spot! Choose 1-9.\n";
            continue;
        }
        number--;
        if(spaces[number] == ' ') {
            spaces[number] = player;
            break;
        }
        else {
            std::cout << "That spot is already taken!\n";
        }
    }
}
void computerMove(char* spaces, char computer){
    int number;
    while (true){
        number = std::rand() % 9;
        if (spaces[number] == ' ') {
            spaces[number] = computer;
            break;
        }
    }
}
bool checkWinner(char* spaces, char player, char computer){
    const int wins[8][3] = {
        {0, 1, 2},
        {3, 4, 5},
        {6, 7, 8},
        {0, 3, 6},
        {1, 4, 7},
        {2, 5, 8},
        {0, 4, 8},
        {2, 4, 6}
    };
    for (int i = 0; i < 8; i++) {
        int a = wins[i][0];
        int b = wins[i][1];
        int c = wins[i][2];
        if (spaces[a] != ' ' &&
            spaces[a] == spaces[b] &&
            spaces[b] == spaces[c]) {
            if (spaces[a] == player) {
                std::cout << "YOU WIN!\n";
            }
            else if (spaces[a] == computer) {
                std::cout << "YOU LOSE!\n";
            }
            return true;
        }
    }
    return false;
}
bool checkTie(char* spaces){
    for (int i = 0; i < 9; i++) {
        if (spaces[i] == ' ') {
            return false;
        }
    }
    std::cout << "IT'S A TIE!\n";
    return true;
}