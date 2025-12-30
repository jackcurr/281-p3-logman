// Project Identifier: 01BD41C3BF016AD7E8B6F837DF18926EC3251350

#include "Options.hpp"
#include <algorithm>
#include <string>
#include <deque>
#include <set>
#include <unordered_set>
#include <list>

using std::deque, std::string, std::getline, std::vector, std::unordered_map, std::cout, std::cin;

struct logEntry
{
    int64_t timestamp;
    string rawTime;
    string rawCat, category, message;

    logEntry() {};
    logEntry(int64_t ts, string rts, string cat, string msg) : timestamp(ts), rawTime(rts), rawCat(cat), message(msg) 
    {
        category = rawCat;
        std::transform(category.begin(), category.end(), category.begin(), [](unsigned char c){ return std::tolower(c); });
    };
};

struct TimestampCompare // TODO: Ensure this method of sorting is valid
{
   bool operator()(logEntry* const& a, logEntry* const& b) const
   {
        if (a->timestamp == b->timestamp)
        {
            if (a->category == b->category)
            {
                return a < b;
            }
            return a->category < b->category;
        }
        return a->timestamp < b->timestamp;
   }
};

struct logPackage
{
    vector<logEntry> logFile;
    vector<logEntry*> excerptList;
    vector<logEntry*> timeSortedlog;
    vector<logEntry*> recentSearches;
    bool prevSearch = false;
    unordered_map<string, vector<logEntry*>> categoryMap;
    unordered_map<string, vector<logEntry*>> keywords;
};

void readLogFile(Options& options, vector<logEntry>& logFile)
{
    size_t entriesRead = 0;
    string ts, cat, msg;
    while (getline(options.logFile, ts, '|'))
    {
        getline(options.logFile, cat, '|');
        getline(options.logFile, msg);
        entriesRead++;

        string rts = ts;
        ts.erase(std::remove(ts.begin(), ts.end(), ':'), ts.end());
        logFile.emplace_back(std::stoll(ts), rts, cat, msg);
    }
    
    cout << entriesRead << " entries read\n";
}

struct TimestampBoundCompare
{
    bool operator()(logEntry* &left, logEntry* &right)
    {
        return left->timestamp < right->timestamp;
    }
    bool operator()(logEntry* &left, int64_t right)
    {
        return left->timestamp < right;
    }
    bool operator()(int64_t left, logEntry* &right)
    {
        return left < right->timestamp;
    }
};

void addRecentSearch(logPackage &logManager, vector<logEntry*>::iterator& start, vector<logEntry*>::iterator& end)
{
    logManager.recentSearches.clear();
    while (start != end) logManager.recentSearches.push_back((*start++));
}

void addRecentSearch(logPackage &logManager, unordered_map<string, vector<logEntry*>>::iterator &key)
{
    logManager.recentSearches.clear();
    for (size_t i = 0; i < (*key).second.size(); ++i)
    {
        logManager.recentSearches.push_back((*key).second[i]);
    }
}

void addRecentSearch(logPackage &logManager, std::vector<logEntry*> &set)
{
    logManager.recentSearches = std::move(set);
}


void processCommand(logPackage &logManager, char& cmd)
{
    string input;
    switch (cmd) {
        case ('q'):
            break;
        case ('#'):
            getline(cin, input);
            break;
        case ('a'): {
            size_t entry;
            cin >> entry;
            if (entry >= logManager.logFile.size()) throw std::invalid_argument("Error: Invalid timestamp");
            logManager.excerptList.push_back(&logManager.logFile[entry]);
            cout << "log entry " << entry << " appended\n";
            break;
        }
        case ('t'): {
            logManager.prevSearch = true;
            string ts;
            getline(cin, ts, '|');
            ts.erase(std::remove(ts.begin(), ts.end(), ':'), ts.end());
            auto low = std::lower_bound(logManager.timeSortedlog.begin(), logManager.timeSortedlog.end(), stoll(ts), TimestampBoundCompare());
            getline(cin, ts);
            ts.erase(std::remove(ts.begin(), ts.end(), ':'), ts.end());
            auto high = std::upper_bound(logManager.timeSortedlog.begin(), logManager.timeSortedlog.end(), stoll(ts), TimestampBoundCompare());
            cout << "Timestamps search: " << high - low << " entries found\n";
            addRecentSearch(logManager, low, high);
            break;
        }
        case ('m'): {
            logManager.prevSearch = true;
            string ts;
            getline(cin, ts);
            ts.erase(std::remove(ts.begin(), ts.end(), ':'), ts.end());
            auto low = std::lower_bound(logManager.timeSortedlog.begin(), logManager.timeSortedlog.end(), stoll(ts), TimestampBoundCompare());
            auto high = std::upper_bound(logManager.timeSortedlog.begin(), logManager.timeSortedlog.end(), stoll(ts), TimestampBoundCompare());
            cout << "Timestamp search: " << high - low << " entries found\n";
            addRecentSearch(logManager, low, high);
            break;
        }
        case ('c'): {
            logManager.prevSearch = true;
            string cat;
            getline(cin, cat);
            cat.erase(0, 1);
            std::transform(cat.begin(), cat.end(), cat.begin(), [](unsigned char c){ return std::tolower(c); });
            auto iter = logManager.categoryMap.find(cat);

            if (iter != logManager.categoryMap.end()) 
            {
                cout << "Category search: " << (*iter).second.size() << " entries found\n";
                addRecentSearch(logManager, iter);
            }
            else 
            {
                cout << "Category search: 0 entries found\n";
                logManager.recentSearches.clear();
            }
            break;
        }
        case ('k'): {
            logManager.prevSearch = true;
            std::vector<logEntry*> result;
            string str, input;
            size_t i = 1;
            char c;
            getline(cin, input);

            do { // Gets the first keyword given
                c = input[i];
                ++i;
                if (std::isalnum(c)) str += static_cast<char>(std::tolower(c));
            }
            while (std::isalnum(c) || str.empty()); 
            
            auto it = logManager.keywords.find(str);
            if (it == logManager.keywords.end()) 
            {
                cout << "Keyword search: 0 entries found\n";
                logManager.recentSearches.clear();
                break;
            }
            result = it->second;
            str.clear();

            while (c != '\0') { // Gets remaining keywords, if any
                c = input[i];
                ++i;
                if (std::isalnum(c)) str += static_cast<char>(std::tolower(c));
                else if (!str.empty())
                {
                    it = logManager.keywords.find(str);
                    if (it == logManager.keywords.end())
                    {
                        cout << "Keyword search: 0 entries found\n";
                        logManager.recentSearches.clear();
                        return;
                    }

                    std::vector<logEntry*> temp;
                    TimestampCompare cmp;
                    std::set_intersection(result.begin(), result.end(), it->second.begin(), it->second.end(), std::inserter(temp, temp.begin()), cmp);
                    result.swap(temp);
                    str.clear();
                }
            }

            cout << "Keyword search: " << result.size() << " entries found\n";
            addRecentSearch(logManager, result);
            break;
        }
        case ('r'): {
            if (!logManager.prevSearch) break;
            for (size_t j = 0; j < logManager.recentSearches.size(); ++j)
            {
                logManager.excerptList.push_back(logManager.recentSearches[j]);
            }
            cout << logManager.recentSearches.size() << " log entries appended\n";
            break;
        }
        case ('d'): {
            ptrdiff_t i;
            cin >> i;
            if (static_cast<size_t>(i) >= logManager.excerptList.size()) return;
            auto iter = logManager.excerptList.begin() + i;
            logManager.excerptList.erase(iter);
            cout << "Deleted excerpt list entry " << i << "\n";
            break;
        }
        case ('b'): {
            ptrdiff_t i;
            cin >> i;
            if (static_cast<size_t>(i) >= logManager.excerptList.size()) return;
            std::rotate(logManager.excerptList.begin(), logManager.excerptList.begin() + i, logManager.excerptList.begin() + (i + 1));
            cout << "Moved excerpt list entry " << i << "\n";
            break;
        }
        case ('e'): {
            ptrdiff_t i;
            cin >> i;
            if (static_cast<size_t>(i) >= logManager.excerptList.size()) return;
            std::rotate(logManager.excerptList.begin() + i, logManager.excerptList.begin() + (i + 1), logManager.excerptList.end());
            cout << "Moved excerpt list entry " << i << "\n";
            break;
        }
        case ('s'): {
            if (logManager.excerptList.empty()) { cout << "excerpt list sorted\n(previously empty)\n"; return; }
            size_t lin = logManager.excerptList.size() - 1;
            auto first = logManager.excerptList[0];
            auto last = logManager.excerptList[lin];
            std::sort(logManager.excerptList.begin(), logManager.excerptList.end(), TimestampCompare());
            cout << "excerpt list sorted\nprevious ordering:\n0|"
            << (first - &logManager.logFile[0]) << "|" << first->rawTime << "|" << first->rawCat << "|" << first->message
            << "\n...\n"
            << lin << "|" << (last - &logManager.logFile[0]) << "|" << last->rawTime << "|" << last->rawCat << "|" << last->message
            << "\nnew ordering:\n";
            first = logManager.excerptList[0];
            last = logManager.excerptList[lin];
            cout << "0|" << (first - &logManager.logFile[0]) << "|" << first->rawTime << "|" << first->rawCat << "|" << first->message
            << "\n...\n"
            << lin << "|" << (last - &logManager.logFile[0]) << "|" << last->rawTime << "|" << last->rawCat << "|" << last->message
            << "\n";
            break;
        }
        case ('l'): {
            if (logManager.excerptList.empty()) { cout << "excerpt list cleared\n(previously empty)\n"; return; }
            size_t lin = logManager.excerptList.size() - 1;
            auto first = logManager.excerptList[0];
            auto last = logManager.excerptList[lin];
            cout << "excerpt list cleared\nprevious contents:\n0|"
            << (first - &logManager.logFile[0]) << "|" << first->rawTime << "|" << first->rawCat << "|" << first->message
            << "\n...\n"
            << lin << "|" << (last - &logManager.logFile[0]) << "|" << last->rawTime << "|" << last->rawCat << "|" << last->message << "\n";
            logManager.excerptList.clear();
            logManager.excerptList.shrink_to_fit();
            break;
        }
        case ('g'): {
            if (logManager.recentSearches.empty()) break;
            for (size_t i = 0; i < logManager.recentSearches.size(); ++i)
            {
                cout << (logManager.recentSearches[i] - logManager.recentSearches[0]) << "|" << logManager.recentSearches[i]->rawTime << "|" << logManager.recentSearches[i]->rawCat << "|" << logManager.recentSearches[i]->message << "\n";
            }
            break;
        }
        case ('p'): {
            if (logManager.excerptList.empty()) break;
            for (auto i = logManager.excerptList.begin(); i != logManager.excerptList.end(); ++i)
            {
                cout << i - logManager.excerptList.begin() << "|" << ((*i) - &logManager.logFile[0]) << "|" << (*i)->rawTime << "|" << (*i)->rawCat << "|" << (*i)->message << "\n";
            }
            break;
        }
    }
}

int main(int argc, char* argv[])
{
    Options options;
    logPackage logManager;
    getOptions(argc, argv, options);

    readLogFile(options, logManager.logFile);
    
    logManager.timeSortedlog.reserve(logManager.logFile.size());
    for (logEntry& l : logManager.logFile)
    {
        // Time Sorted Vector Setup
        logManager.timeSortedlog.push_back(&l);

        // Keyword Map Setup
    }
    
    std::sort(logManager.timeSortedlog.begin(), logManager.timeSortedlog.end(), TimestampCompare());
    
    for (logEntry*& l : logManager.timeSortedlog)
    {
        logManager.categoryMap[l->category].push_back(l);
        
        string str;
        for (char &c : l->message)
        {
            if (isalnum(c)) str += static_cast<char>(std::tolower(c));
            else if (!str.empty())
            {
                if (logManager.keywords[str].empty() || (logManager.keywords[str][logManager.keywords[str].size() - 1]) != l) logManager.keywords[str].push_back(l);
                str.clear();
            }
        }
        if (str != "" && (logManager.keywords[str].empty() || (logManager.keywords[str][logManager.keywords[str].size() - 1]) != l)) logManager.keywords[str].push_back(l);
        str.clear();
        for (char &c : l->category)
        {
            if (isalnum(c)) str += static_cast<char>(std::tolower(c));
            else if (!str.empty())
            {
                if (logManager.keywords[str].empty() || (logManager.keywords[str][logManager.keywords[str].size() - 1]) != l) logManager.keywords[str].push_back(l);
                str.clear();
            }
        }
        if (str != "" && (logManager.keywords[str].empty() || (logManager.keywords[str][logManager.keywords[str].size() - 1]) != l)) logManager.keywords[str].push_back(l);
        str.clear();
    }

    char cmd;
    do {
        cout << "% ";
        cin >> cmd;
        if (cin.fail()) {
        std::cerr << "cin entered fail state: exiting" << std::endl;
        exit(1);
        }
        try {
            processCommand(logManager, cmd);
        } catch (std::invalid_argument &e) {
            std::cerr << e.what() << "\n";
        }
    } while (cmd != 'q');
}