#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <string>

// Имя файла, в котором будет храниться прогресс.
const std::string SAVE_FILE = "savegame.txt";

// Все данные, описывающие текущее состояние игры.
struct GameState {
    int year = 1;
    int population = 100;
    double wheat = 2800;
    int land = 1000;

    // Результаты предыдущего года.
    int starved = 0;
    int arrived = 0;
    bool plague = false;
    int harvested = 0;
    int yieldPerAcre = 0;
    int rats = 0;

    // Данные для вычисления среднегодовой смертности.
    long long totalStarved = 0;
    long long totalPopulation = 0;
};

// Проверяет, существует ли файл сохранения.
bool saveExists() {
    std::ifstream file(SAVE_FILE);
    return file.good();
}

// Записывает состояние игры в файл.
bool saveGame(const GameState& state) {
    std::ofstream file(SAVE_FILE);

    if (!file) {
        std::cout << "Не удалось сохранить игру.\n";
        return false;
    }

    file << state.year << '\n'
        << state.population << '\n'
        << state.wheat << '\n'
        << state.land << '\n'
        << state.starved << '\n'
        << state.arrived << '\n'
        << state.plague << '\n'
        << state.harvested << '\n'
        << state.yieldPerAcre << '\n'
        << state.rats << '\n'
        << state.totalStarved << '\n'
        << state.totalPopulation << '\n';

    return true;
}

// Читает состояние игры из файла.
bool loadGame(GameState& state) {
    std::ifstream file(SAVE_FILE);
    GameState loaded;

    if (!(file >> loaded.year
        >> loaded.population
        >> loaded.wheat
        >> loaded.land
        >> loaded.starved
        >> loaded.arrived
        >> loaded.plague
        >> loaded.harvested
        >> loaded.yieldPerAcre
        >> loaded.rats
        >> loaded.totalStarved
        >> loaded.totalPopulation)) {
        return false;
    }

    state = loaded;
    return true;
}

// Возвращает случайное целое число из диапазона [min, max].
int randomInt(int min, int max, std::mt19937& generator) {
    std::uniform_int_distribution<int> distribution(min, max);
    return distribution(generator);
}

// Спрашивает число до тех пор, пока пользователь не введёт
// корректное целое неотрицательное значение.
int readNonNegative(const std::string& prompt) {
    int value;

    while (true) {
        std::cout << prompt;

        if (std::cin >> value && value >= 0) {
            return value;
        }

        std::cout << "Введите целое неотрицательное число.\n";
        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(),
            '\n'
        );
    }
}

// Выводит ежегодный доклад советника.
void showReport(const GameState& state, int price) {
    std::cout << "\nМой повелитель, соизволь поведать тебе\n";
    std::cout << "В году " << state.year << " твоего правления:\n";

    // В первом году результатов предыдущего года ещё нет.
    if (state.year > 1) {
        if (state.starved > 0) {
            std::cout << state.starved
                << " человек умерли от голода.\n";
        }

        if (state.arrived > 0) {
            std::cout << state.arrived
                << " человек прибыли в город.\n";
        }

        if (state.plague) {
            std::cout << "Чума уничтожила половину населения.\n";
        }
    }

    std::cout << "Население: " << state.population
        << " человек.\n";

    if (state.year > 1) {
        std::cout << "Собрано " << state.harvested
            << " бушелей пшеницы, по "
            << state.yieldPerAcre << " с акра.\n";

        std::cout << "Крысы уничтожили " << state.rats
            << " бушелей.\n";
    }

    std::cout << "В амбарах: " << state.wheat
        << " бушелей пшеницы.\n";
    std::cout << "Земля: " << state.land << " акров.\n";
    std::cout << "Цена акра: " << price << " бушелей.\n\n";
}

// Проводит один раунд.
// false означает досрочное окончание игры.
bool playRound(GameState& state, std::mt19937& generator) {
    const int price = randomInt(17, 26, generator);
    showReport(state, price);

    // Покупка земли.
    int buy = 0;
    long long purchaseCost = 0;

    while (true) {
        buy = readNonNegative("Сколько акров земли купить? ");
        purchaseCost = 1LL * buy * price;

        if (purchaseCost <= state.wheat) {
            break;
        }

        std::cout << "Недостаточно пшеницы для покупки.\n";
    }

    state.wheat -= purchaseCost;
    state.land += buy;

    // Продажа земли.
    int sell = 0;

    while (true) {
        sell = readNonNegative("Сколько акров земли продать? ");

        if (sell <= state.land) {
            break;
        }

        std::cout << "У города нет столько земли.\n";
    }

    state.land -= sell;
    state.wheat += 1LL * sell * price;

    // Пшеница, выделенная на еду.
    int food = 0;

    while (true) {
        food = readNonNegative(
            "Сколько бушелей пшеницы использовать как еду? "
        );

        if (food <= state.wheat) {
            break;
        }

        std::cout << "Недостаточно пшеницы.\n";
    }

    state.wheat -= food;

    // Посев земли.
    int sown = 0;
    double seedCost = 0;

    while (true) {
        sown = readNonNegative("Сколько акров земли засеять? ");
        seedCost = sown * 0.5;

        if (sown <= state.land &&
            sown <= state.population * 10 &&
            seedCost <= state.wheat) {
            break;
        }

        std::cout
            << "Нельзя засеять столько: проверь землю, людей и пшеницу.\n";
    }

    state.wheat -= seedCost;

    // Подсчёт умерших от голода.
    const int populationAtStart = state.population;
    const int fedPeople = std::min(populationAtStart, food / 20);

    state.starved = populationAtStart - fedPeople;
    state.totalStarved += state.starved;
    state.totalPopulation += populationAtStart;

    // Досрочный проигрыш.
    if (state.starved > populationAtStart * 0.45) {
        std::cout
            << "Слишком много людей умерло от голода. Вы свергнуты!\n";

        std::remove(SAVE_FILE.c_str());
        return false;
    }

    state.population -= state.starved;

    // Сбор урожая.
    state.yieldPerAcre = randomInt(1, 6, generator);
    state.harvested = sown * state.yieldPerAcre;
    state.wheat += state.harvested;

    // Крысы уничтожают от 0 до 7 процентов пшеницы.
    const int maxRats = static_cast<int>(state.wheat * 0.07);
    state.rats = randomInt(0, maxRats, generator);
    state.wheat -= state.rats;

    // Прибытие новых жителей.
    state.arrived = static_cast<int>(
        state.starved / 2.0 +
        (5 - state.yieldPerAcre) * state.wheat / 600.0 +
        1
        );

    // Количество прибывших должно находиться от 0 до 50.
    state.arrived = std::max(0, std::min(50, state.arrived));
    state.population += state.arrived;

    // Чума возникает с вероятностью 15 процентов.
    state.plague = randomInt(1, 100, generator) <= 15;

    if (state.plague) {
        // Целочисленное деление само отбрасывает дробную часть.
        state.population /= 2;
    }

    ++state.year;
    return true;
}

// Вычисляет итоговые показатели и выводит оценку правления.
void showFinalResult(const GameState& state) {
    const double p = state.totalPopulation == 0
        ? 0.0
        : 100.0 * state.totalStarved / state.totalPopulation;

    const double l = state.population == 0
        ? 0.0
        : static_cast<double>(state.land) / state.population;

    std::cout << "\nПравление окончено!\n";
    std::cout << "Среднегодовой процент умерших от голода: "
        << p << "%.\n";
    std::cout << "Акров земли на жителя: " << l << ".\n";

    if (p > 33 && l < 7) {
        std::cout
            << "Плохо: народ устроил бунт и изгнал вас из города.\n";
    }
    else if (p > 10 && l < 9) {
        std::cout
            << "Удовлетворительно: народ не желает видеть вас правителем.\n";
    }
    else if (p > 3 && l < 10) {
        std::cout
            << "Хорошо: многие хотели бы видеть вас правителем снова.\n";
    }
    else {
        std::cout << "Отлично: никто не справился бы лучше!\n";
    }
}

// Точка входа: выполнение программы начинается здесь.
int main() {
    GameState state;

    setlocale(LC_ALL, "Russian"); // или ".UTF8", если файл в UTF-8
    std::cout << "Привет, мир!" << std::endl;

    // Генератор случайных чисел.
    std::mt19937 generator(std::random_device{}());

    // Если есть сохранение, предлагаем его загрузить.
    if (saveExists()) {
        std::cout
            << "Найдено сохранение. Продолжить игру? (y/n): ";

        char answer;
        std::cin >> answer;

        if ((answer == 'y' || answer == 'Y') && loadGame(state)) {
            std::cout << "Сохранение загружено.\n";
        }
        else {
            std::cout << "Начинаем новую игру.\n";
            state = GameState{};
        }
    }

    // Главный цикл игры: максимум 10 раундов.
    while (state.year <= 10) {
        // Автоматическое сохранение в начале каждого раунда.
        saveGame(state);

        std::cout
            << "\nПрогресс сохранён. Введите q для выхода "
            "или любую другую клавишу для продолжения: ";

        std::string command;
        std::cin >> command;

        if (command == "q") {
            std::cout << "Игра сохранена. До встречи!\n";
            return 0;
        }

        // false означает, что игрок досрочно проиграл.
        if (!playRound(state, generator)) {
            return 0;
        }
    }

    // Сюда программа попадает после успешного завершения 10 раундов.
    showFinalResult(state);

    // Завершённую игру больше не нужно продолжать.
    std::remove(SAVE_FILE.c_str());

    return 0;
}