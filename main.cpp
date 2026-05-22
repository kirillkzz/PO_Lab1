#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <iomanip>
#include <random>

using namespace std;
using namespace std::chrono;

void calculateDifference(int startRow, int endRow, const vector<vector<int>>& A, const vector<vector<int>>& B, vector<vector<int>>& C) {
    for (int i = startRow; i < endRow; ++i) {
        for (int j = 0; j < A.size(); ++j) {
            C[i][j] = A[i][j] - B[i][j];
        }
    }
}

void linearDifference(const vector<vector<int>>& A, const vector<vector<int>>& B, vector<vector<int>>& C) {
    for (int i = 0; i < A.size(); ++i) {
        for (int j = 0; j < A.size(); ++j) {
            C[i][j] = A[i][j] - B[i][j];
        }
    }
}

bool checkCorrectness(const vector<vector<int>>& seqC, const vector<vector<int>>& parC) {
    for (int i = 0; i < seqC.size(); ++i) {
        for (int j = 0; j < seqC.size(); ++j) {
            if (seqC[i][j] != parC[i][j]) {
                return false;
            }
        }
    }
    return true;
}

int main() {
    int logicalCores = thread::hardware_concurrency();
    int physicalCores = logicalCores > 1 ? logicalCores / 2 : 1;

    vector<int> sizes = {100, 1000, 5000, 10000};
    
    vector<int> threadCounts = {
        physicalCores / 2 > 0 ? physicalCores / 2 : 1,
        physicalCores,
        logicalCores,
        logicalCores * 2,
        logicalCores * 4,
        logicalCores * 8,
        logicalCores * 16
    };

    for (int n : sizes) {
        cout << "Matrix size: " << n << "x" << n << "\n";
        
        vector<vector<int>> A(n, vector<int>(n));
        vector<vector<int>> B(n, vector<int>(n));
        vector<vector<int>> seqC(n, vector<int>(n));

        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                A[i][j] = rand() % 1000;
                B[i][j] = rand() % 1000;
            }
        }

        auto startSeq = high_resolution_clock::now();
        linearDifference(A, B, seqC);
        auto endSeq = high_resolution_clock::now();
        
        double seqTime = duration_cast<nanoseconds>(endSeq - startSeq).count() * 1e-9;
        cout << "Linear execution time: " << fixed << setprecision(6) << seqTime << " s\n";

        for (int tc : threadCounts) {
            vector<vector<int>> parC(n, vector<int>(n));
            vector<thread> threads;

            auto startPar = high_resolution_clock::now();

            int rowsPerThread = n / tc;
            int remainingRows = n % tc;

            for (int t = 0; t < tc; ++t) {
                int startRow = t * rowsPerThread + min(t, remainingRows);
                int endRow = startRow + rowsPerThread + (t < remainingRows ? 1 : 0);
                
                if (startRow < endRow) {
                    threads.emplace_back(calculateDifference, startRow, endRow, cref(A), cref(B), ref(parC));
                }
            }

            for (auto& th : threads) {
                if (th.joinable()) {
                    th.join();
                }
            }

            auto endPar = high_resolution_clock::now();
            double parTime = duration_cast<nanoseconds>(endPar - startPar).count() * 1e-9;

            string correct = checkCorrectness(seqC, parC) ? "Yes" : "No";

            cout << "Threads: " << tc << "\tTime: " << fixed << setprecision(6) << parTime << " s\tCorrect: " << correct << "\n";
        }
        cout << "-----------------------------------\n";
    }

    return 0;
}