#include <iostream>
#include <vector>
#include <string>
#include <set>
#include <ctime>
#include <cmath>

using namespace std;

struct Record {
    int id;
    string key;
    vector<string> text;
};

class CoinGenerator {
public:
    int generate() {
        int number = 0;

        for (int i = 0; i < 8; i++) {
            int bit = rand() % 2;
            number = (number << 1) | bit;
        }

        return number;
    }
};

const int TABLE_SIZE = 16;

class HashTable {
private:
    vector<Record> table[TABLE_SIZE];

public:
    int hashFunction(const string& key) {
        int sum = 0;

        for (char c : key)
            sum += c;

        return sum % TABLE_SIZE;
    }

    void insert(const Record& record) {
        int index = hashFunction(record.key);
        table[index].push_back(record);
    }

    Record* find(const string& key) {
        int index = hashFunction(key);

        for (auto& rec : table[index]) {
            if (rec.key == key)
                return &rec;
        }

        return nullptr;
    }

    void print() {
        cout << "\n===== HASH TABLE =====\n";

        for (int i = 0; i < TABLE_SIZE; i++) {
            cout << "[" << i << "] ";

            for (auto& rec : table[i]) {
                cout << rec.key << " ";
            }

            cout << endl;
        }
    }
};

struct Posting {
    string word;
    set<int> docs;
};

class InvertedIndex {
private:
    vector<Posting> index;

public:
    void addWord(const string& word, int docId) {

        for (auto& posting : index) {
            if (posting.word == word) {
                posting.docs.insert(docId);
                return;
            }
        }

        Posting p;
        p.word = word;
        p.docs.insert(docId);

        index.push_back(p);
    }

    vector<int> searchWord(const string& word) {

        vector<int> result;

        for (auto& posting : index) {

            if (posting.word == word) {

                for (int id : posting.docs)
                    result.push_back(id);

                return result;
            }
        }

        return result;
    }

    vector<int> searchTwoWords(const string& w1,
        const string& w2) {

        set<int> first;
        set<int> second;

        for (auto& posting : index) {

            if (posting.word == w1)
                first = posting.docs;

            if (posting.word == w2)
                second = posting.docs;
        }

        vector<int> result;

        for (int id : first) {
            if (second.count(id))
                result.push_back(id);
        }

        return result;
    }

    void print() {

        cout << "\n===== INVERTED INDEX =====\n";

        for (auto& posting : index) {

            cout << posting.word << " -> ";

            for (int id : posting.docs)
                cout << id << " ";

            cout << endl;
        }
    }
};

// ===== Генерація ключа =====
string generateKey(CoinGenerator& gen) {

    int len = 3 + gen.generate() % 6;

    string key;

    for (int i = 0; i < len; i++) {
        key += char('a' + gen.generate() % 26);
    }

    return key;
}

int main() {

    srand(time(nullptr));

    CoinGenerator gen;

    vector<string> dictionary = {
        "apple",
        "banana",
        "orange",
        "table",
        "chair",
        "house",
        "garden",
        "school",
        "student",
        "teacher",
        "phone",
        "water",
        "music",
        "window",
        "computer"
    };

    vector<Record> records;

    HashTable hashTable;
    InvertedIndex invertedIndex;

    set<string> uniqueKeys;

    // ===== Генерація 20 записів =====

    for (int i = 1; i <= 20; i++) {

        string key;

        do {
            key = generateKey(gen);
        } while (uniqueKeys.count(key));

        uniqueKeys.insert(key);

        int wordCount = 3 + gen.generate() % 4;

        vector<string> text;

        for (int j = 0; j < wordCount; j++) {

            string word =
                dictionary[
                    gen.generate() % dictionary.size()
                ];

            text.push_back(word);
        }

        Record rec;
        rec.id = i;
        rec.key = key;
        rec.text = text;

        records.push_back(rec);

        hashTable.insert(rec);

        for (auto& word : text)
            invertedIndex.addWord(word, rec.id);
    }

    // ===== Виведення записів =====

    cout << "===== RECORDS =====\n";

    for (auto& rec : records) {

        cout << rec.id << " | "
            << rec.key << " | ";

        for (auto& word : rec.text)
            cout << word << " ";

        cout << endl;
    }

    hashTable.print();
    invertedIndex.print();

    // ===== Завдання А =====

    string K;

    cout << "\nEnter key K: ";
    cin >> K;

    Record* found = hashTable.find(K);

    if (found) {

        cout << "\nRecord found\n";

        cout << "ID: "
            << found->id
            << "\nText: ";

        for (auto& word : found->text)
            cout << word << " ";

        cout << endl;
    }
    else {
        cout << "Key not found\n";
    }

    // ===== Завдання Б =====

    string w;

    cout << "\nEnter word w: ";
    cin >> w;

    auto docs = invertedIndex.searchWord(w);

    cout << "Documents: ";

    for (int id : docs)
        cout << id << " ";

    cout << endl;

    // ===== Завдання В =====

    string w1, w2;

    cout << "\nEnter w1 w2: ";
    cin >> w1 >> w2;

    auto commonDocs =
        invertedIndex.searchTwoWords(w1, w2);

    cout << "Documents with both words: ";

    for (int id : commonDocs)
        cout << id << " ";

    cout << endl;

    // ===== Перевірка генератора =====

    const int N = 1000;

    vector<int> numbers;

    for (int i = 0; i < N; i++)
        numbers.push_back(gen.generate());

    double mean = 0;

    for (int x : numbers)
        mean += x;

    mean /= N;

    double variance = 0;

    for (int x : numbers)
        variance += (x - mean) * (x - mean);

    variance /= N;

    vector<int> intervals(10, 0);

    for (int x : numbers) {

        int bucket = x / 26;

        if (bucket > 9)
            bucket = 9;

        intervals[bucket]++;
    }

    double expected = N / 10.0;
    double chiSquare = 0;

    for (int count : intervals) {
        chiSquare +=
            ((count - expected) * (count - expected))
            / expected;
    }

    cout << "\n===== GENERATOR TEST =====\n";

    cout << "Mean = " << mean << endl;
    cout << "Variance = "
        << variance << endl;

    cout << "Chi-square = "
        << chiSquare << endl;

    return 0;
}
