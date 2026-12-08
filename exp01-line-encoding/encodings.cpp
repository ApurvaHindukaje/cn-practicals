#include <iostream>
#include <vector>
#include <string>
using namespace std;

// Draw a line-encoded waveform using a 2D character matrix (5 rows x N cols)
// Row 0: +V horizontal level
// Row 1: Vertical transition between +V and 0
// Row 2: 0V axis / horizontal level
// Row 3: Vertical transition between 0 and -V
// Row 4: -V horizontal level
void drawGraph2D(const string& title, const vector<int>& levels, const string& data, int halvesPerBit) {
    const int ROWS = 5;
    const int CELL_W = (halvesPerBit == 1) ? 6 : 3; // 6 columns per bit for every encoding
    const int totalCols = (int)levels.size() * CELL_W;

    vector<vector<char>> matrix(ROWS, vector<char>(totalCols, ' '));

    auto levelToRow = [](int lvl) -> int {
        if (lvl == 1) return 0;
        if (lvl == -1) return 4;
        return 2;
    };

    for (size_t i = 0; i < levels.size(); i++) {
        int colStart = (int)i * CELL_W;
        int row = levelToRow(levels[i]);

        // Fill horizontal level segment in the 2D matrix
        for (int c = 0; c < CELL_W; c++) {
            matrix[row][colStart + c] = '-';
        }

        // Draw vertical transition in the 2D matrix if level changed from previous slot
        if (i > 0 && levels[i] != levels[i - 1]) {
            int prevRow = levelToRow(levels[i - 1]);
            int rMin = min(prevRow, row);
            int rMax = max(prevRow, row);
            for (int r = rMin; r <= rMax; r++) {
                matrix[r][colStart] = '|';
            }
        }
    }

    cout << "\n=== " << title << " ===\n";

    // Print aligned bit header (6 columns per bit)
    cout << "Bits : ";
    for (char bit : data) {
        cout << "  " << bit << "   ";
    }
    cout << "\n";

    const char* rowLabels[ROWS] = { "+V   | ", "     | ", " 0   | ", "     | ", "-V   | " };
    for (int r = 0; r < ROWS; r++) {
        cout << rowLabels[r];
        for (int c = 0; c < totalCols; c++) {
            cout << matrix[r][c];
        }
        cout << "\n";
    }
}

int main() {
    string data;
    cout << "Enter binary data (e.g., 1011001): ";
    cin >> data;

    for (char bit : data) {
        if (bit != '0' && bit != '1') {
            cout << "Invalid input! Please enter only 0s and 1s.\n";
            return 1;
        }
    }

    vector<int> unipolar, polar, nrzi, ami;
    vector<int> manchester, diffManchester;

    int nrziLevel = -1;
    int amiLast = -1;
    int diffPrev = 1;

    for (char bit : data) {
        // 1. Unipolar NRZ: 1 -> +V, 0 -> 0
        unipolar.push_back(bit == '1' ? 1 : 0);

        // 2. Polar NRZ (NRZ-L): 1 -> +V, 0 -> -V
        polar.push_back(bit == '1' ? 1 : -1);

        // 3. NRZ-I (NRZ Inverted): 1 -> invert, 0 -> no change
        if (bit == '1')
            nrziLevel = -nrziLevel;
        nrzi.push_back(nrziLevel);

        // 4. Bipolar AMI: 0 -> 0, 1 -> alternating +V / -V
        if (bit == '1') {
            amiLast = -amiLast;
            ami.push_back(amiLast);
        } else {
            ami.push_back(0);
        }

        // 5. Manchester (IEEE 802.3): 1 -> -V to +V, 0 -> +V to -V
        if (bit == '1') {
            manchester.push_back(-1);
            manchester.push_back(1);
        } else {
            manchester.push_back(1);
            manchester.push_back(-1);
        }

        // 6. Differential Manchester: 0 -> transition at start, 1 -> no transition at start; always mid-bit transition
        if (bit == '0')
            diffPrev = -diffPrev;
        diffManchester.push_back(diffPrev);
        diffPrev = -diffPrev;
        diffManchester.push_back(diffPrev);
    }

    drawGraph2D("Unipolar NRZ", unipolar, data, 1);
    drawGraph2D("Polar NRZ", polar, data, 1);
    drawGraph2D("NRZ Inverted (NRZ-I)", nrzi, data, 1);
    drawGraph2D("Bipolar Encoding (AMI)", ami, data, 1);
    drawGraph2D("Manchester Encoding", manchester, data, 2);
    drawGraph2D("Differential Manchester Encoding", diffManchester, data, 2);

    return 0;
}
