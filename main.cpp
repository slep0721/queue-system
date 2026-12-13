#include <cstddef>
#include <exception>
#include <iostream>
#include <queue>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

// 候位客人資料結構
struct Customer {
    int id;            // 排隊編號（從 1 開始自動發放、不重複）
    std::string name;  // 客人姓名

    /*
     * 【要求 3】為什麼電話要用 std::string 而不是 int？
     * 1. 前導零問題：台灣手機號碼（如 "0912345678"）與市話（如 "0224622192"）皆以 0 開頭；
     *    若使用 int 儲存，開頭的 0 會自動被捨去（變成 912345678）。
     * 2. 格式與長度限制：電話常包含 '-'、'+'、空白或分機符號（如 "0912-345-678"、"+886-912345678"），
     *    且 32 位元 int 最大值僅約 21 億（2,147,483,647），遇到含國碼或超過 10 碼的電話會發生溢位。
     * 3. 資料語意：電話號碼屬於識別用文字，不會拿來進行加減乘除等數值運算，使用 std::string 最恰當。
     */
    std::string phone; // 聯絡電話
};

// 去除字串前後空白字元
std::string trim(const std::string& str) {
    const std::string whitespace = " \t\r\n";
    const std::size_t start = str.find_first_not_of(whitespace);
    if (start == std::string::npos) {
        return "";
    }
    const std::size_t end = str.find_last_not_of(whitespace);
    return str.substr(start, end - start + 1);
}

// 嘗試將輸入字串完整轉成 int，避免因非數字輸入造成 std::cin 進入失敗狀態或程式當掉
bool tryParseInt(const std::string& input, int& outValue) {
    const std::string cleaned = trim(input);
    if (cleaned.empty()) {
        return false;
    }
    try {
        std::size_t parsedChars = 0;
        const int parsed = std::stoi(cleaned, &parsedChars);
        if (parsedChars != cleaned.size()) {
            return false; // 拒絕如 "1abc" 這類夾雜非數字字元的輸入
        }
        outValue = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// 安全讀取整數（若輸入非數字會提示重新輸入，遇到 EOF 則回傳 false）
bool readInt(const std::string& prompt, int& outValue) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            return false;
        }
        if (tryParseInt(line, outValue)) {
            return true;
        }
        std::cout << "輸入錯誤：請輸入有效的整數數字！\n";
    }
}

// 安全讀取非空白字串（遇到 EOF 則回傳 false）
bool readNonEmptyString(const std::string& prompt, std::string& outValue) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            return false;
        }
        const std::string cleaned = trim(line);
        if (!cleaned.empty()) {
            outValue = cleaned;
            return true;
        }
        std::cout << "輸入不可為空白，請重新輸入！\n";
    }
}

/*
 * 功能 1：登記候位
 * 時間複雜度：O(1)
 * 說明：std::queue::size() 與 std::queue::push() 皆為常數時間 O(1)
 * （若額外計入讀取姓名與電話字串複製成本，則為 O(L)，L 為字串長度）。
 */
bool registerCustomer(std::queue<Customer>& waitQueue, int& nextId) {
    std::string name;
    std::string phone;

    if (!readNonEmptyString("請輸入客人姓名：", name)) {
        return false;
    }
    if (!readNonEmptyString("請輸入聯絡電話：", phone)) {
        return false;
    }

    /*
     * 【要求 4】為什麼「排隊編號」不等於「前面還有幾組」？
     * 1. 「排隊編號（nextId）」是餐廳從 1 號開始單調遞增發放的歷史流水號，
     *    即使前面的客人已被叫號移除（pop），編號也不會減少或重複發放。
     * 2. 「前面還有幾組（aheadCount）」指的是此刻仍留在佇列中等待的人數（即尚未被服務的組數）。
     * 3. 舉例：依序登記 1(小明)、2(怡君)、3(志豪)，叫號移除 1 號小明後，
     *    再登記雅婷時，她的排隊編號是 4 號，但前面實際只剩下 2 組（怡君與志豪），故 4 != 2。
     */
    const int assignedId = nextId++;
    const std::size_t aheadCount = waitQueue.size();
    waitQueue.push(Customer{assignedId, name, phone});

    std::cout << "登記成功！您是 " << assignedId << " 號，前面還有 " << aheadCount << " 組。\n";
    return true;
}

/*
 * 功能 2：叫下一位
 * 時間複雜度：O(1)
 * 說明：empty()、front()、pop() 皆為常數時間 O(1)。
 */
void callNextCustomer(std::queue<Customer>& waitQueue) {
    // 【要求 1】不可在佇列為空時直接呼叫 front() 或 pop()（會造成未定義行為）
    if (waitQueue.empty()) {
        std::cout << "目前沒有候位客人，無法叫號！\n";
        return;
    }

    const Customer nextCustomer = waitQueue.front();
    waitQueue.pop();

    std::cout << "請下一位入場 -> 編號：" << nextCustomer.id
              << " 號｜姓名：" << nextCustomer.name
              << "｜電話：" << nextCustomer.phone << "\n";
}

/*
 * 功能 3：看下一位（僅查看不移除）
 * 時間複雜度：O(1)
 * 說明：empty() 與 front() 皆為常數時間 O(1)。
 */
void peekNextCustomer(const std::queue<Customer>& waitQueue) {
    // 【要求 1】不可在佇列為空時直接呼叫 front()
    if (waitQueue.empty()) {
        std::cout << "目前沒有候位客人！\n";
        return;
    }

    const Customer& nextCustomer = waitQueue.front();
    std::cout << "下一位候位客人 -> 編號：" << nextCustomer.id
              << " 號｜姓名：" << nextCustomer.name
              << "｜電話：" << nextCustomer.phone << "\n";
}

/*
 * 功能 4：候位名單（從第一位到最後一位全部印出，原佇列不可被改變）
 * 時間複雜度：O(n)，n 為目前候位組數
 * 說明：std::queue 不提供走訪器（iterator），必須先複製一份佇列 O(n)，
 *       再透過 front() 與 pop() 逐筆取出並印出共執行 n 次，整體為 O(n)。
 */
void printWaitingList(const std::queue<Customer>& waitQueue) {
    if (waitQueue.empty()) {
        std::cout << "目前候位名單為空。\n";
        return;
    }

    // 【要求 2】只能使用 std::queue 提供的操作：複製一份再逐筆 front() + pop()
    std::queue<Customer> temp = waitQueue;
    std::size_t aheadCount = 0;

    std::cout << "=== 目前候位名單（共 " << temp.size() << " 組）===\n";
    while (!temp.empty()) {
        const Customer& c = temp.front();
        std::cout << "順位 " << (aheadCount + 1)
                  << "（前面 " << aheadCount << " 組）｜"
                  << c.id << " 號｜" << c.name << "｜" << c.phone << "\n";
        temp.pop();
        ++aheadCount;
    }
}

/*
 * 功能 5：查順位（輸入排隊編號，印出前面還有幾組；不在名單裡要說明）
 * 時間複雜度：O(n)，n 為目前候位組數
 * 說明：複製一份佇列需要 O(n) 時間與空間，接著逐筆 pop() 比對編號，
 *       最壞情況需檢查全部 n 筆資料，故整體時間複雜度為 O(n)。
 */
bool queryCustomerRank(const std::queue<Customer>& waitQueue) {
    int targetId = 0;
    if (!readInt("請輸入要查詢的排隊編號：", targetId)) {
        return false;
    }

    // 【要求 2】只能使用 std::queue 提供的操作：複製一份再逐筆搜尋
    std::queue<Customer> temp = waitQueue;
    std::size_t aheadCount = 0;

    while (!temp.empty()) {
        const Customer& c = temp.front();
        if (c.id == targetId) {
            std::cout << "查詢結果：" << targetId << " 號（" << c.name
                      << "）前面還有 " << aheadCount << " 組。\n";
            return true;
        }
        temp.pop();
        ++aheadCount;
    }

    std::cout << "查詢結果：" << targetId << " 號不在候位名單裡。\n";
    return true;
}

void printMenu() {
    std::cout << "\n========== 海大餐廳排隊系統 ==========\n"
              << "1. 登記候位\n"
              << "2. 叫下一位\n"
              << "3. 看下一位\n"
              << "4. 候位名單\n"
              << "5. 查順位\n"
              << "0. 打烊\n"
              << "======================================\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    std::queue<Customer> waitQueue;
    int nextId = 1; // 系統從 1 開始自動發放、永不重複的排隊編號

    while (true) {
        printMenu();

        int choice = -1;
        // 【要求 5】選單輸入不是數字時不會當掉，readInt 會提示重新輸入
        if (!readInt("請選擇功能（0~5）：", choice)) {
            std::cout << "\n偵測到輸入結束，系統已關閉。\n";
            break;
        }

        if (choice == 0) {
            // 功能 0 打烊：時間複雜度 O(1)（結束迴圈；離開程式時釋放剩餘 n 筆佇列節點為 O(n)）
            std::cout << "海大餐廳已打烊！今日結束時尚有 " << waitQueue.size() << " 組未入場。\n";
            break;
        }

        switch (choice) {
            case 1:
                if (!registerCustomer(waitQueue, nextId)) {
                    std::cout << "\n偵測到輸入結束，系統已關閉。\n";
                    return 0;
                }
                break;
            case 2:
                callNextCustomer(waitQueue);
                break;
            case 3:
                peekNextCustomer(waitQueue);
                break;
            case 4:
                printWaitingList(waitQueue);
                break;
            case 5:
                if (!queryCustomerRank(waitQueue)) {
                    std::cout << "\n偵測到輸入結束，系統已關閉。\n";
                    return 0;
                }
                break;
            default:
                std::cout << "無效的選項，請輸入 0 ~ 5 之間的數字！\n";
                break;
        }
    }

    return 0;
}
