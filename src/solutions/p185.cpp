#include <Eigen/Dense>
#include <unsupported/Eigen/CXX11/Tensor>

#include <array>
#include <iostream>
#include <string_view>


constexpr auto RAW_GUESSES = std::to_array<std::string_view>({
    // clang-format off
    "5616185650518293;2",
    "3847439647293047;1",
    "5855462940810587;3",
    "9742855507068353;3",
    "4296849643607543;3",
    "3174248439465858;1",
    "4513559094146117;2",
    "7890971548908067;3",
    "8157356344118483;1",
    "2615250744386899;2",
    "8690095851526254;3",
    "6375711915077050;1",
    "6913859173121360;1",
    "6442889055042768;2",
    "2321386104303845;0",
    "2326509471271448;2",
    "5251583379644322;2",
    "1748270476758276;3",
    "4895722652190306;1",
    "3041631117224635;3",
    "1841236454324589;3",
    "2659862637316867;2",
    // clang-format on
});

// constexpr auto RAW_GUESSES = std::to_array<std::string_view>({
//     // clang-format off
//     "90342;2",
//     "70794;0",
//     "39458;2",
//     "34109;1",
//     "51545;2",
//     "12531;1",
//     // clang-format on
// });

constexpr size_t NGUESSES = RAW_GUESSES.size();

constexpr size_t NPLACES = RAW_GUESSES[0].size() - 2;

/**
 * Parsed guess, from the raw data.
 */
struct Guess {
    int correct;
    std::array<int8_t, NPLACES> digits;
};

/**
 * Candidate solution, in the graph traversal.
 * @param place Current place index.
 * @param sum Current running sum of digit multiplicities.
 * @param corrects Current number of "correct" against the guesses, relative to `place`.
 * @param digits Current digits, working in reverse order.
 */
struct Candidate {
    int place;
    int sum;
    std::array<int8_t, NGUESSES> corrects;
    std::array<int8_t, NPLACES> digits;
};

inline int char2int(char c)
{
    const char i = c - '0';
    assert(0 <= i && i < 10);
    return i;
}

/**
 * Check `digit` at given `place` against `guesses`, updating the `current_correct` in-place.
 */
bool check_corrects(
    const std::array<Guess, NGUESSES>& guesses,
    size_t place,
    int8_t digit,
    std::array<int8_t, NGUESSES>& current_corrects)
{
    for (size_t n = 0; n < NGUESSES; ++n) {
        if (guesses[n].digits[place] == digit) {
            if (current_corrects[n] == 0) {
                return false;
            }
            current_corrects[n]--;
        }
    }
    return true;
}

int main()
{
    // === parse raw data =====================================================

    // list of parsed guesses
    std::array<Guess, NGUESSES> guesses;

    // sum of `correct` across all guesses
    int sum_correct = 0;  // equals 44

    // `mults(i, d)` = number of times digit `d` appears in place `i` across all guesses
    Eigen::ArrayXXi mults = Eigen::ArrayXXi::Zero(NPLACES, 10);

    for (size_t n = 0; n < NGUESSES; ++n) {
        assert(RAW_GUESSES[n].size() == NPLACES + 2);
        for (size_t i = 0; i < NPLACES; ++i) {
            const int8_t digit = char2int(RAW_GUESSES[n][i]);
            guesses[n].digits[i] = digit;
            mults(i, digit)++;
        }
        const int correct = char2int(RAW_GUESSES[n][NPLACES + 1]);
        guesses[n].correct = correct;
        sum_correct += correct;
    }

    std::cout << mults << std::endl << std::endl;

    // === preparing graph ====================================================

    // sum of the largest digit multiplicity, across all places.
    const int MAX_S = mults.rowwise().maxCoeff().sum();  // equals 77

    // `graph(i, s, d)` = 1 if we could reach a sum `s` in place `i` by adding the digit multiplicity of digit `d`,
    // = 0 otherwise.
    Eigen::Tensor<bool, 3> graph(NPLACES, MAX_S + 1, 10);
    graph.setZero();

    std::vector<bool> occupied(MAX_S + 1, false);
    occupied[0] = true;

    for (size_t i = 0; i < NPLACES; ++i) {
        std::vector<bool> next_occupied(MAX_S + 1, false);
        for (int s = 0; s <= MAX_S; ++s) {
            if (!occupied[s]) {
                continue;
            }
            for (uint8_t d = 0; d < 10; ++d) {
                const int new_s = s + mults(i, d);
                next_occupied[new_s] = true;
                graph(i, new_s, d) = true;
            }
        }
        occupied = next_occupied;
    }

    // === graph traversal ====================================================

    // we start at the last digit and make our way forwards. all paths are guaranteed to have sum of digit
    // multiplicities equal to `sum_correct`.

    std::array<int8_t, NGUESSES> initial_correct;
    for (size_t n = 0; n < NGUESSES; ++n) {
        initial_correct[n] = guesses[n].correct;
    }

    std::vector<Candidate> stack;
    stack.push_back(Candidate{NPLACES - 1, sum_correct, initial_correct, {}});

    int count = 0;
    while (!stack.empty()) {
        const auto candidate = std::move(stack.back());
        stack.pop_back();

        const auto i = candidate.place;
        const auto s = candidate.sum;

        if (i == -1) {
            // done graph traversal
            count++;
            // continue;
            printf("i=%d, s=%d, array=", i, s);
            for (auto x : candidate.digits) {
                printf("%d", x);
            }
            printf("\n");
            continue;
        }

        for (uint8_t d = 0; d < 10; ++d) {
            if (graph(i, s, d)) {
                const int new_s = s - mults(i, d);
                Candidate new_candidate(i - 1, new_s, candidate.corrects, candidate.digits);
                new_candidate.digits[i] = d;
                // check corrects
                if (!check_corrects(guesses, i, d, new_candidate.corrects)) {
                    continue;
                }
                stack.push_back(std::move(new_candidate));
            }
        }
    }
    printf("count=%d\n", count);

    return 0;
}
