#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <set>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <iomanip>

// структура для хранения статистики слова в конкретном документе
struct WordStats
{
    int count = 0;
    double tf = 0.0;
    double tfidf = 0.0;
};

// глобальные структуры данных
std::unordered_map<std::string, std::unordered_map<std::string, int>> doc_word_counts;
std::unordered_map<std::string, int> doc_total_words;
std::unordered_map<std::string, int> word_doc_freq;
std::vector<std::string> document_names;
int N = 0;

// функция для приведения строки к нижнему регистру и удаления пунктуации
std::string preprocess(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(), 
        [](unsigned char c) -> char {
            if (std::ispunct(c)) return ' ';
            return std::tolower(c);
        });
    return result;
}

// функция загрузки документов
void loadDocuments(const std::string &listFile)
{
    std::ifstream infile(listFile);
    if (!infile.is_open())
    {
        std::cerr << "Error: Could not open " << listFile << std::endl;
        return;
    }

    std::string filename;
    while (std::getline(infile, filename))
    {
        filename.erase(0, filename.find_first_not_of(" \n\r\t"));
        filename.erase(filename.find_last_not_of(" \n\r\t") + 1);

        if (filename.empty())
            continue;

        document_names.push_back(filename);

        std::ifstream docFile(filename);
        if (!docFile.is_open())
        {
            std::cerr << "Warning: Could not open document " << filename << std::endl;
            continue;
        }

        std::stringstream buffer;
        buffer << docFile.rdbuf();
        std::string content = buffer.str();

        std::string processedContent = preprocess(content);
        std::istringstream iss(processedContent);
        std::string word;

        int totalWords = 0;
        std::unordered_map<std::string, int> wordCounts;
        std::set<std::string> uniqueWordsInDoc;

        while (iss >> word)
        {
            wordCounts[word]++;
            uniqueWordsInDoc.insert(word);
            totalWords++;
        }

        doc_word_counts[filename] = wordCounts;
        doc_total_words[filename] = totalWords;

        for (const auto &w : uniqueWordsInDoc)
        {
            word_doc_freq[w]++;
        }

        docFile.close();
    }
    N = document_names.size();
    infile.close();
}

// функция вычисления IDF
double calculateIDF(const std::string &word)
{
    int df = 0;
    if (word_doc_freq.find(word) != word_doc_freq.end())
    {
        df = word_doc_freq[word];
    }
    if (df == 0)
        return 0.0;
    return std::log(static_cast<double>(N) / df) + 1.0;
}

// функция вычисления TF
double calculateTF(const std::string &word, const std::string &doc)
{
    if (doc_total_words[doc] == 0)
        return 0.0;
    int count = 0;
    if (doc_word_counts[doc].find(word) != doc_word_counts[doc].end())
    {
        count = doc_word_counts[doc][word];
    }
    return static_cast<double>(count) / doc_total_words[doc];
}

// обработка запроса word
void handleWordQuery(const std::string &word)
{
    std::cout << "Word: " << word << std::endl;
    std::cout << "Documents total: " << N << std::endl;

    int docsWithWord = 0;
    if (word_doc_freq.find(word) != word_doc_freq.end())
    {
        docsWithWord = word_doc_freq[word];
    }
    std::cout << "Documents with word: " << docsWithWord << std::endl;

    double idf = calculateIDF(word);
    std::cout << std::fixed << std::setprecision(4) << "IDF: " << idf << std::endl;

    std::cout << "Appears in:" << std::endl;
    for (const auto &doc : document_names)
    {
        if (doc_word_counts[doc].find(word) != doc_word_counts[doc].end())
        {
            std::cout << "- " << doc << std::endl;
        }
    }
}

// обработка запроса word in doc
void handleWordInDocQuery(const std::string &word, const std::string &doc)
{
    std::cout << "Word: " << word << std::endl;
    std::cout << "Document: " << doc << std::endl;

    int count = 0;
    if (doc_word_counts[doc].find(word) != doc_word_counts[doc].end())
    {
        count = doc_word_counts[doc][word];
    }
    std::cout << "Count: " << count << std::endl;

    double tf = calculateTF(word, doc);
    double idf = calculateIDF(word);
    double tfidf = tf * idf;

    std::cout << std::fixed << std::setprecision(4) << "TF: " << tf << std::endl;
    std::cout << std::fixed << std::setprecision(4) << "TF-IDF: " << tfidf << std::endl;
}

// обработка запроса doc
void handleDocQuery(const std::string &doc)
{
    std::cout << "Document: " << doc << std::endl;
    std::cout << "Total words: " << doc_total_words[doc] << std::endl;

    // подсчет уникальных слов
    int uniqueWords = doc_word_counts[doc].size();
    std::cout << "Unique words: " << uniqueWords << std::endl;

    std::cout << "Top words:" << std::endl;

    // вектор пар (слово, tf-idf) для сортировки
    std::vector<std::pair<std::string, double>> wordScores;
    for (const auto &pair : doc_word_counts[doc])
    {
        const std::string &w = pair.first;
        double tf = calculateTF(w, doc);
        double idf = calculateIDF(w);
        double tfidf = tf * idf;
        wordScores.push_back({w, tfidf});
    }

    // сортировка с использованием лямбда-функции
    std::sort(wordScores.begin(), wordScores.end(), [](const auto &a, const auto &b)
              {
        if (a.second != b.second) {
            return a.second > b.second; 
        }
        return a.first < b.first; });

    // вывод топ-5 слов
    int limit = std::min(5, static_cast<int>(wordScores.size()));
    for (int i = 0; i < limit; ++i)
    {
        std::cout << (i + 1) << ". " << wordScores[i].first
                  << "(" << std::fixed << std::setprecision(4) << wordScores[i].second << ")" << std::endl;
    }
}

// обработка запроса query
void handleQuery(const std::vector<std::string> &queryWords)
{
    std::cout << "Query: ";
    for (size_t i = 0; i < queryWords.size(); ++i)
    {
        if (i > 0)
            std::cout << " ";
        std::cout << queryWords[i];
    }
    std::cout << std::endl;

    std::vector<std::pair<std::string, double>> docScores;

    for (const auto &doc : document_names)
    {
        double totalScore = 0.0;
        for (const auto &word : queryWords)
        {
            double tf = calculateTF(word, doc);
            double idf = calculateIDF(word);
            totalScore += tf * idf;
        }
        if (totalScore > 0)
        {
            docScores.push_back({doc, totalScore});
        }
    }

    // cортировка результатов поиска
    std::sort(docScores.begin(), docScores.end(), [](const auto &a, const auto &b)
              {
        if (a.second != b.second) {
            return a.second > b.second;
        }
        return a.first < b.first; });

    std::cout << "Results:" << std::endl;
    for (size_t i = 0; i < docScores.size(); ++i)
    {
        std::cout << (i + 1) << ". " << docScores[i].first
                  << "(" << std::fixed << std::setprecision(4) << docScores[i].second << ")" << std::endl;
    }
}

int main()
{
    loadDocuments("documents.txt");

    if (N == 0)
    {
        std::cerr << "No documents loaded. Exiting." << std::endl;
        return 1;
    }

    std::cout << "Loaded " << N << " documents." << std::endl;
    std::cout << "Enter commands (WORD, WORD_IN_DOC, DOC, QUERY) or 'exit' to quit:" << std::endl;

    std::string line;
    while (std::getline(std::cin, line))
    {
        if (line.empty())
            continue;

        std::istringstream iss(line);
        std::string command;
        iss >> command;

        if (command == "exit" || command == "quit")
        {
            break;
        }
        else if (command == "WORD")
        {
            std::string word;
            iss >> word;
            if (!word.empty())
            {
                handleWordQuery(word);
            }
            else
            {
                std::cout << "Invalid command format." << std::endl;
            }
        }
        else if (command == "WORD_IN_DOC")
        {
            std::string word, doc;
            iss >> word >> doc;
            if (!word.empty() && !doc.empty())
            {
                handleWordInDocQuery(word, doc);
            }
            else
            {
                std::cout << "Invalid command format." << std::endl;
            }
        }
        else if (command == "DOC")
        {
            std::string doc;
            iss >> doc;
            if (!doc.empty())
            {
                handleDocQuery(doc);
            }
            else
            {
                std::cout << "Invalid command format." << std::endl;
            }
        }
        else if (command == "QUERY")
        {
            std::vector<std::string> queryWords;
            std::string word;
            while (iss >> word)
            {
                queryWords.push_back(word);
            }
            if (!queryWords.empty())
            {
                handleQuery(queryWords);
            }
            else
            {
                std::cout << "Invalid command format." << std::endl;
            }
        }
        else
        {
            std::cout << "Unknown command: " << command << std::endl;
        }

        std::cout << std::endl;
    }

    return 0;
}