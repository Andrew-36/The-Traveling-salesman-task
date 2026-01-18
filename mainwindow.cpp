#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "QDebug"
#include "QTimer"
#include "QElapsedTimer"

#include <queue>
#include <vector>
#include <random>
#include <algorithm>
#include <cmath>
#include <numeric>


std::vector<std::vector<double>> DistanceMatrix;

//АЛГОРИТМЫ РЕШЕНИЯ

//Метод ветвей и границ
class VetveyAndGranits {
public:
    struct Solution {
        double cost;
        std::vector<int> rout;
    };

private:
    // Новый метод для расчёта нижней границы с использованием вектора visited
    static double calculateLowerBound(const std::vector<std::vector<double>>& graph,
                                      const std::vector<bool>& visited,
                                      double currentCost) {
        int n = graph.size();
        double bound = currentCost;
        // Для каждого непосещённого города добавляем минимальную стоимость ребра
        for (int i = 0; i < n; ++i) {
            if (!visited[i]) {
                double minEdge = std::numeric_limits<double>::max();
                for (int j = 0; j < n; ++j) {
                    if (i != j) {
                        minEdge = std::min(minEdge, graph[i][j]);
                    }
                }
                bound += minEdge;
            }
        }
        return bound;
    }

    // Рекурсивная функция для ветвей и границ, реализующая поиск в глубину (DFS)
    static void branchAndBound(const std::vector<std::vector<double>>& graph,
                               int level,
                               double cost,
                               std::vector<int>& path,
                               std::vector<bool>& visited,
                               double& bestCost,
                               std::vector<int>& bestPath) {
        int n = graph.size();

        // Если маршрут составлен полностью, возвращаемся в начальный город
        if (level == n - 1) {
            double totalCost = cost + graph[path[level]][0];
            if (totalCost < bestCost) {
                bestCost = totalCost;
                bestPath = path;
            }
            return;
        }

        // Перебираем все остальные города, не посещённые ранее
        for (int i = 1; i < n; ++i) {
            if (!visited[i]) {
                double newCost = cost + graph[path[level]][i];
                path[level + 1] = i;
                visited[i] = true;

                double bound = calculateLowerBound(graph, visited, newCost);
                // Если нижняя граница меньше лучшей найденной стоимости,
                // продолжаем исследование данной ветви, иначе отсекаем
                if (bound < bestCost) {
                    branchAndBound(graph, level + 1, newCost, path, visited, bestCost, bestPath);
                }
                // Возвращаем состояние для следующей итерации
                visited[i] = false;
            }
        }
    }

public:
    static Solution solve(const std::vector<std::vector<double>>& graph) {
        int n = graph.size();
        double bestCost = std::numeric_limits<double>::max();
        std::vector<int> bestPath(n);
        std::vector<int> path(n);
        std::vector<bool> visited(n, false);

        // Инициализируем маршрут: начинаем с города 0
        path[0] = 0;
        visited[0] = true;

        branchAndBound(graph, 0, 0.0, path, visited, bestCost, bestPath);

        Solution result;
        result.cost = bestCost;
        result.rout = bestPath;
        return result;
    }
};
//Метод ветвей и границ


//Муравьиный алгоритм
class AntAlgorithm {
private:
    std::vector<std::vector<double>> distances;      // матрица расстояний
    std::vector<std::vector<double>> pheromones;     // матрица феромонов
    int cityCount;                         // количество городов
    int antCount;                          // количество муравьев
    int IterationCount;                     // максимальное число итераций
    double evaporationRate;                // скорость испарения феромона
    double alpha;                          // влияние феромона
    double beta;                           // влияние расстояния
    int eliteAntCount;                     // количество элитных муравьев
    double elitePheromoneWeight;           // вес феромона элитных муравьев

    // Генератор случайных чисел
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<> dis;

public:
    AntAlgorithm(const std::vector<std::vector<double>>& dist,
        int ants,
        int iterations,
        double p,
        double a,
        double b,
        int eliteAnts,
        double eliteWeight)
        : distances(dist),
        cityCount(dist.size()),
        antCount(ants),
        IterationCount(iterations),
        evaporationRate(p),
        alpha(a),
        beta(b),
        eliteAntCount(eliteAnts),
        elitePheromoneWeight(eliteWeight),
        gen(rd()),
        dis(0.0, 1.0) {

        // Инициализация матрицы феромонов
        pheromones = std::vector<std::vector<double>>(cityCount, std::vector<double>(cityCount, 1.0));
    }

    // Структура для хранения результата
    struct Result {
        std::vector<int> route;
        double distance;
    };

    // Вычисление длины маршрута
    double calculateRouteDistance(const std::vector<int>& route) {
        double totalDistance = 0;
        for (int i = 0; i < cityCount - 1; i++) {
            totalDistance += distances[route[i]][route[i + 1]];
        }
        totalDistance += distances[route.back()][route[0]]; // возврат в начальный город
        return totalDistance;
    }

    // Построение маршрута одним муравьем
    std::vector<int> antRoute(int startCity) {
        std::vector<int> route;
        std::vector<bool> visited(cityCount, false);

        route.push_back(startCity);
        visited[startCity] = true;

        while (std::abs(route.size()) < cityCount) {
            int currentCity = route.back();
            int nextCity = selectNextCity(currentCity, visited);

            route.push_back(nextCity);
            visited[nextCity] = true;
        }

        return route;
    }

    // Выбор следующего города
    int selectNextCity(int currentCity, const std::vector<bool>& visited) {
        std::vector<double> probabilities(cityCount, 0.0);
        double total = 0.0;

        // Вычисление вероятностей
        for (int i = 0; i < cityCount; i++) {
            if (!visited[i]) {
                probabilities[i] = pow(pheromones[currentCity][i], alpha) *
                    pow(1.0 / distances[currentCity][i], beta);
                total += probabilities[i];
            }
        }

        // Рулеточный выбор
        double r = dis(gen) * total;
        double sum = 0.0;

        for (int i = 0; i < cityCount; i++) {
            if (!visited[i]) {
                sum += probabilities[i];
                if (sum >= r) {
                    return i;
                }
            }
        }

        // Если что-то пошло не так, возвращаем первый непосещенный город
        for (int i = 0; i < cityCount; i++) {
            if (!visited[i]) return i;
        }

        return -1;
    }

    // Обновление феромонов
    void updatePheromones(const std::vector<Result>& antResults, const std::vector<Result>& eliteResults) {
        // Испарение феромона
        for (int i = 0; i < cityCount; i++) {
            for (int j = 0; j < cityCount; j++) {
                pheromones[i][j] *= (1.0 - evaporationRate);
            }
        }

        // Добавление нового феромона от обычных муравьев
        for (const auto& result : antResults) {
            double pheromoneToAdd = 1.0 / result.distance;
            for (int i = 0; i < cityCount - 1; i++) {
                int city1 = result.route[i];
                int city2 = result.route[i + 1];
                pheromones[city1][city2] += pheromoneToAdd;
                pheromones[city2][city1] += pheromoneToAdd;
            }
            int city1 = result.route.back();
            int city2 = result.route[0];
            pheromones[city1][city2] += pheromoneToAdd;
            pheromones[city2][city1] += pheromoneToAdd;
        }

        // Добавление усиленного феромона от элитных муравьев
        for (const auto& elite : eliteResults) {
            double elitePheromoneToAdd = (elitePheromoneWeight / elite.distance);
            for (int i = 0; i < cityCount - 1; i++) {
                int city1 = elite.route[i];
                int city2 = elite.route[i + 1];
                pheromones[city1][city2] += elitePheromoneToAdd;
                pheromones[city2][city1] += elitePheromoneToAdd;
            }
            int city1 = elite.route.back();
            int city2 = elite.route[0];
            pheromones[city1][city2] += elitePheromoneToAdd;
            pheromones[city2][city1] += elitePheromoneToAdd;
        }
    }

    // Модифицированный метод решения
    Result solve() {
        Result bestResult;
        bestResult.distance = std::numeric_limits<double>::max();
        std::vector<Result> eliteResults;

        for (int iteration = 0; iteration < IterationCount; iteration++) {
           std::vector<Result> antResults;

            // Построение маршрутов всеми муравьями
            for (int ant = 0; ant < antCount; ant++) {
                Result antResult;
                antResult.route = antRoute(0);
                antResult.distance = calculateRouteDistance(antResult.route);
                antResults.push_back(antResult);

                // Обновление лучшего результата
                if (antResult.distance < bestResult.distance) {
                    bestResult = antResult;
                }
            }

            // Сортировка результатов для выбора элитных муравьев
            sort(antResults.begin(), antResults.end(),
                [](const Result& a, const Result& b) {
                    return a.distance < b.distance;
                });

            // Обновление списка элитных маршрутов
            eliteResults.clear();
            for (int i = 0; i < std::min(eliteAntCount, (int)antResults.size()); i++) {
                eliteResults.push_back(antResults[i]);
            }

            // Обновление феромонов с учетом элитных муравьев
            updatePheromones(antResults, eliteResults);

        }

        // Вывод прогресса

        return bestResult;
    }
};
//Муравьиный алгоритм


//Алгоритм отжига
class AlgorithmOtjick {
private:
    std::vector<std::vector<double>> distances;  // матрица расстояний
    int cityCount;                     // количество городов
    double initialTemp;                // начальная температура
    double finalTemp;                  // конечная температура
    double coolingRate;                // коэффициент охлаждения
    int iterationsTemp;             // итераций на одной температуре

    // Генератор случайных чисел
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<> dis;

public:
    AlgorithmOtjick(const std::vector<std::vector<double>>& dist,
        double initTemp,
        double finTemp,
        double coolRate,
        int itersPerTemp)
        : distances(dist),
        cityCount(dist.size()),
        initialTemp(initTemp),
        finalTemp(finTemp),
        coolingRate(coolRate),
        iterationsTemp(itersPerTemp),
        gen(rd()),
        dis(0.0, 1.0) {
    }

    // Структура для хранения решения
    struct Solution {
        std::vector<int> route;
        double distance;
    };

    // Вычисление длины маршрута
    double calculateDistance(const std::vector<int>& route) {
        double totalDistance = 0;
        for (int i = 0; i < cityCount - 1; i++) {
            totalDistance += distances[route[i]][route[i + 1]];
        }
        // Добавляем расстояние от последнего города до первого (который всегда 0)
        totalDistance += distances[route.back()][0];
        return totalDistance;
    }

    // Создание начального решения
    Solution generateInitialSolution() {
        Solution sol;
        sol.route.resize(cityCount);

        // Первый город (индекс 0) всегда остается первым
        sol.route[0] = 0;

        // Заполняем остальные позиции оставшимися городами
        for (int i = 1; i < cityCount; i++) {
            sol.route[i] = i;
        }

        // Перемешиваем только города со второй позиции
        shuffle(sol.route.begin() + 1, sol.route.end(), gen);

        sol.distance = calculateDistance(sol.route);
        return sol;
    }

    // Создание нового решения путем небольшого изменения текущего
    Solution generateNeighbor(const Solution& current) {
        Solution neighbor = current;

        // Выбираем случайный метод модификации маршрута
        std::uniform_int_distribution<> methodDis(0, 2);
        int method = methodDis(gen);

        // Модифицируем распределение, чтобы не затрагивать первый город
        std::uniform_int_distribution<> cityDis(1, cityCount - 1);

        switch (method) {
        case 0: { // Обмен двух городов
            int i = cityDis(gen);
            int j = cityDis(gen);
            std::swap(neighbor.route[i], neighbor.route[j]);
            break;
        }
        case 1: { // Реверс подпоследовательности
            int i = cityDis(gen);
            int j = cityDis(gen);
            if (i > j) std::swap(i, j);
            reverse(neighbor.route.begin() + i, neighbor.route.begin() + j + 1);
            break;
        }
        case 2: { // Вставка города в новую позицию
            int from = cityDis(gen);
            int to = cityDis(gen);
            int city = neighbor.route[from];
            neighbor.route.erase(neighbor.route.begin() + from);
            neighbor.route.insert(neighbor.route.begin() + to, city);
            break;
        }
        }

        neighbor.distance = calculateDistance(neighbor.route);
        return neighbor;
    }

    // Критерий принятия нового решения
    bool acceptNeighbor(double currentDistance, double neighborDistance, double temperature) {
        if (neighborDistance <= currentDistance) {
            return true;
        }

        double probability = exp((currentDistance - neighborDistance) / temperature);
        return dis(gen) < probability;
    }

    // Основной метод решения
    Solution solve() {
        Solution current = generateInitialSolution();
        Solution best = current;

        double temperature = initialTemp;

        int noImprovementCount = 0;
        const int maxNoImprovement = 100; // Максимальное число итераций без улучшения

        while (temperature > finalTemp && noImprovementCount < maxNoImprovement) {
            bool improved = false;

            for (int i = 0; i < iterationsTemp; i++) {
                Solution neighbor = generateNeighbor(current);

                if (acceptNeighbor(current.distance, neighbor.distance, temperature)) {
                    current = neighbor;

                    if (current.distance < best.distance) {
                        best = current;
                        improved = true;
                    }
                }
            }

            if (!improved) {
                noImprovementCount++;
            }
            else {
                noImprovementCount = 0;
            }

            temperature *= coolingRate;
        }

        return best;
    }
};
//Алгоритм отжига


//Жадный алгоритм
class JadnyAlgorithm {
private:
    std::vector<std::vector<double>> distances; // матрица расстояний
    int cityCount;                    // количество городов

public:
    JadnyAlgorithm(const std::vector<std::vector<double>>& dist) : distances(dist) {
        cityCount = distances.size();
    }

    // Структура для хранения результата
    struct Result {
        std::vector<int> route;        // маршрут
        double totalDistance;     // общая длина маршрута
    };

    // Основная функция решения задачи
    Result solve(int startCity = 0) {
        Result result;
        result.totalDistance = 0;

        // Инициализация списка непосещенных городов
        std::vector<bool> visited(cityCount, false);

        // Добавляем стартовый город в маршрут
        result.route.push_back(startCity);
        visited[startCity] = true;

        int currentCity = startCity;

        // Пока не посетим все города
        while (std::abs(result.route.size()) < cityCount) {
            int nextCity = -1;
            double minDistance = std::numeric_limits<double>::max();

            // Ищем ближайший непосещенный город
            for (int i = 0; i < cityCount; i++) {
                if (!visited[i] && distances[currentCity][i] < minDistance) {
                    minDistance = distances[currentCity][i];
                    nextCity = i;
                }
            }

            // Добавляем найденный город в маршрут
            result.route.push_back(nextCity);
            visited[nextCity] = true;
            result.totalDistance += minDistance;
            currentCity = nextCity;
        }

        // Добавляем расстояние возврата в начальный город
        result.totalDistance += distances[currentCity][startCity];

        return result;
    }
};
//Жадный алгоритм


//Генетический алгоритм
class GeneticAlgorithm {
private:
    std::vector<std::vector<double>> distances; // матрица расстояний
    int cityCount;                    // количество городов
    int populationSize;              // размер популяции
    int generations;                 // количество поколений
    double mutationRate;             // вероятность мутации

    // Структура для хромосомы (маршрута)
    struct Chromosome {
        std::vector<int> route;
        double suitability;
    };

    std::vector<Chromosome> population;

    // Генератор случайных чисел
    std::random_device rd;
    std::mt19937 gen;

public:
    GeneticAlgorithm(const std::vector<std::vector<double>>& dist, int popSize, int gens, double mutRate)
        : distances(dist), populationSize(popSize), generations(gens), mutationRate(mutRate), gen(rd()) {
        cityCount = distances.size();
    }

    // Создание начальной популяции
    void initializePopulation() {
        population.clear();
        for (int i = 0; i < populationSize; i++) {
            Chromosome chrom;
            chrom.route.resize(cityCount);

            // Первый город всегда в начале
            chrom.route[0] = 0;

            // Заполняем остальные позиции остальными городами
            for (int j = 1; j < cityCount; j++) {
                chrom.route[j] = j;
            }

            // Перемешиваем только города со второй позиции
            std::shuffle(chrom.route.begin() + 1, chrom.route.end(), gen);

            chrom.suitability = calculateFitness(chrom.route);
            population.push_back(chrom);
        }
    }


    // Вычисление пригодности (общая длина маршрута)
    double calculateFitness(const std::vector<int>& route) {
        double totalDistance = 0;
        for (int i = 0; i < cityCount - 1; i++) {
            totalDistance += distances[route[i]][route[i + 1]];
        }
        // Добавляем расстояние от последнего города до первого (который всегда 0)
        totalDistance += distances[route.back()][0];
        return 1.0 / totalDistance; // чем меньше расстояние, тем выше пригодность
    }

    // Выбор родителя методом рулетки
    Chromosome selectParent() {
        double totalFitness = 0;
        for (const auto& chrom : population) {
            totalFitness += chrom.suitability;
        }

        // Создаем случайное число в диапозоне от 0 до totalFitness
        std::uniform_real_distribution<> dis(0, totalFitness);
        double point = dis(gen);

        double sum = 0;
        for (const auto& chrom : population) {
            sum += chrom.suitability;
            if (sum >= point) {
                return chrom;
            }
        }
        return population.back();
    }

    // Кроссовер (OX - Order Crossover)
    std::vector<int> crossover(const std::vector<int>& parent1, const std::vector<int>& parent2) {
        std::uniform_int_distribution<> dis(1, cityCount - 1); // Начинаем с 1
        int start = dis(gen);
        int end = dis(gen);
        if (start > end) std::swap(start, end);

        std::vector<int> child(cityCount, -1);
        std::vector<bool> used(cityCount, false);

        // Первый город всегда остается первым
        child[0] = 0;
        used[0] = true;

        // Копируем участок из первого родителя
        for (int i = start; i <= end; i++) {
            child[i] = parent1[i];
            used[parent1[i]] = true;
        }

        // Заполняем оставшиеся позиции из второго родителя
        int j = 0;
        for (int i = 1; i < cityCount; i++) {
            if (i >= start && i <= end) continue;
            while (j < cityCount && used[parent2[j]]) j++;
            if (j < cityCount) {
                child[i] = parent2[j];
                used[parent2[j]] = true;
            }
        }

        return child;
    }

    // Мутация (swap mutation)
    void mutate(std::vector<int>& route) {
        std::uniform_real_distribution<> dis(0, 1);
        if (dis(gen) < mutationRate) {
            std::uniform_int_distribution<> pos(1, cityCount - 1); // Начинаем с 1
            int pos1 = pos(gen);
            int pos2 = pos(gen);
            std::swap(route[pos1], route[pos2]);
        }
    }

    // Основной алгоритм
    std::vector<int> solve() {
        initializePopulation();

        for (int gen = 0; gen < generations; gen++) {
            std::vector<Chromosome> newPopulation;

            // Элитизм - сохраняем лучшую особь
            auto bestChrom = *max_element(population.begin(), population.end(),
                [](const Chromosome& a, const Chromosome& b) {
                    return a.suitability < b.suitability;
                });
            newPopulation.push_back(bestChrom);

            // Создаем новое поколение
            while (std::abs(newPopulation.size()) < populationSize) {
                Chromosome parent1 = selectParent();
                Chromosome parent2 = selectParent();

                Chromosome child;
                child.route = crossover(parent1.route, parent2.route);
                mutate(child.route);
                child.suitability = calculateFitness(child.route);

                newPopulation.push_back(child);
            }

            population = newPopulation;
        }

        // Находим лучший маршрут
        auto bestRoute = max_element(population.begin(), population.end(),
            [](const Chromosome& a, const Chromosome& b) {
                return a.suitability < b.suitability;
            });

        return bestRoute->route;
    }

};

double Distance(std::vector<int> graf, std::vector<std::vector<double>> &distance)
{
    double totalDistance = 0;
    for (int i = 0; i < std::abs(graf.size()) - 1; i++) {
        totalDistance += distance[graf[i]][graf[i + 1]];
    }
    totalDistance += distance[graf.back()][graf[0]];

    return totalDistance;
}
//Генетический алгоритм

//Алгоритм упругой нейросети
class NeuroAlgorithm {
private:
    // Улучшенные параметры алгоритма
    int num_neurons;    // Увеличено количество нейронов
    double K;           // Уменьшен коэффициент упругости
    double alpha;       // Увеличен начальный радиус влияния
    double beta;      // Замедлено уменьшение alpha
    int max_iterations; // Увеличено количество итераций
    double min_alpha;  // Минимальное значение alpha

    std::vector<std::vector<double>> distances;
    std::vector<double> neuron_positions;
    int num_cities;

    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<> dis;

    void initializeNeurons() {
        neuron_positions.resize(num_neurons);
        // Равномерное распределение нейронов
        for (int i = 0; i < num_neurons; i++) {
            neuron_positions[i] = i * (num_cities / static_cast<double>(num_neurons));
        }
    }

    double influence(int winner, int neuron, double alpha) {
        int d = std::min(
            std::abs(winner - neuron),
            std::min(
                std::abs(winner - neuron + num_neurons),
                std::abs(winner - neuron - num_neurons)
            )
        );
        return exp(-d * d / (2 * alpha * alpha));
    }

    double neuronCityDistance(double neuron_pos, int city) {
        int pos1 = static_cast<int>(neuron_pos) % num_cities;
        int pos2 = (pos1 + 1) % num_cities;
        double frac = neuron_pos - floor(neuron_pos);
        return (1 - frac) * distances[city][pos1] + frac * distances[city][pos2];
    }

    // Добавлена функция локальной оптимизации 2-opt
    void optimize2Opt(std::vector<int>& route) {
        bool improved = true;
        while (improved) {
            improved = false;
            for (int i = 0; i < num_cities - 2; i++) {
                for (int j = i + 2; j < num_cities; j++) {
                    double current_dist = distances[route[i]][route[i + 1]] +
                        distances[route[j]][route[(j + 1) % num_cities]];
                    double new_dist = distances[route[i]][route[j]] +
                        distances[route[i + 1]][route[(j + 1) % num_cities]];

                    if (new_dist < current_dist) {
                        reverse(route.begin() + i + 1, route.begin() + j + 1);
                        improved = true;
                    }
                }
            }
        }
    }

public:
    NeuroAlgorithm(const std::vector<std::vector<double>>& distances_matrix, int NumNeuro, double Koef, double Alfa, double Beta, int MaxIter, double MinAlfa)
        : distances(distances_matrix), num_neurons(NumNeuro), K(Koef), alpha(Alfa), beta(Beta), max_iterations(MaxIter), min_alpha(MinAlfa),
        num_cities(distances_matrix.size()),
        gen(rd()),
        dis(0.0, 1.0) {
        initializeNeurons();
    }

    std::vector<int> solve() {
        //qDebug() << num_neurons << "  " << K << "  " << alpha << "  " <<beta << "  "<< max_iterations<<"  "<<min_alpha;
        double current_alpha = alpha;
        std::vector<double> best_positions = neuron_positions;
        double best_length = std::numeric_limits<double>::max();

        for (int iteration = 0; iteration < max_iterations && current_alpha > min_alpha; iteration++) {
            // Случайный порядок обработки городов
            std::vector<int> cities(num_cities);
            std::iota(cities.begin(), cities.end(), 0);
            std::shuffle(cities.begin(), cities.end(), gen);

            for (int city : cities) {
                int winner = 0;
                double min_dist = std::numeric_limits<double>::max();

                for (int i = 0; i < num_neurons; i++) {
                    double dist = neuronCityDistance(neuron_positions[i], city);
                    if (dist < min_dist) {
                        min_dist = dist;
                        winner = i;
                    }
                }

                for (int i = 0; i < num_neurons; i++) {
                    double inf = influence(winner, i, current_alpha);
                    double delta = K * inf * (city - neuron_positions[i]);
                    neuron_positions[i] += delta;

                    while (neuron_positions[i] >= num_cities)
                        neuron_positions[i] -= num_cities;
                    while (neuron_positions[i] < 0)
                        neuron_positions[i] += num_cities;
                }
            }

            current_alpha *= beta;

        }

        // Формирование маршрута
        std::vector<int> route(num_cities);
        std::vector<bool> used(num_cities, false);
        std::vector<std::pair<double, int>> sorted_neurons;

        for (int i = 0; i < num_neurons; i++) {
            sorted_neurons.push_back({ neuron_positions[i], i });
        }
        sort(sorted_neurons.begin(), sorted_neurons.end());

        int route_index = 0;
        for (const auto& neuron : sorted_neurons) {
            if (route_index >= num_cities) break;

            int nearest_city = -1;
            double min_dist = std::numeric_limits<double>::max();

            for (int city = 0; city < num_cities; city++) {
                if (!used[city]) {
                    double dist = neuronCityDistance(neuron.first, city);
                    if (dist < min_dist) {
                        min_dist = dist;
                        nearest_city = city;
                    }
                }
            }

            if (nearest_city != -1) {
                route[route_index++] = nearest_city;
                used[nearest_city] = true;
            }
        }

        // Применяем локальную оптимизацию
        optimize2Opt(route);

        return route;
    }

    double calculateRouteLength(const std::vector<int>& route) {
        double length = 0;
        for (size_t i = 0; i < route.size() - 1; i++) {
            length += distances[route[i]][route[i + 1]];
        }
        length += distances[route.back()][route[0]];
        return length;
    }
};
//Алгоритм упругой нейросети

//АЛГОРИТМЫ РЕШЕНИЯ===================================================================================


MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->btn_matrix->setEnabled(false);
    ui->spinBox_matrix->setEnabled(false);
    ui->spinBox_Min->setEnabled(false);
    ui->spinBox_Max->setEnabled(false);
    ui->btn_solve->setEnabled(false);

    connect(ui->radiobtn_vetvey, SIGNAL(clicked()),this, SLOT(StartVetvey()));
    connect(ui->radiobtn_ants, SIGNAL(clicked()),this, SLOT(StartAnts()));
    connect(ui->radiobtn_otjik, SIGNAL(clicked()),this, SLOT(StartOtjik()));
    connect(ui->radiobtn_jadny, SIGNAL(clicked()),this, SLOT(StartJadny()));
    connect(ui->radiobtn_genetik, SIGNAL(clicked()),this, SLOT(StartGenetik()));
    connect(ui->radiobtn_neuro, SIGNAL(clicked()),this, SLOT(StartNeuro()));

    connect(ui->btn_matrix, SIGNAL(clicked()),this, SLOT(GenerateMatrix()));

    connect(ui->btn_solve, SIGNAL(clicked()),this, SLOT(Solve()));

    ms = 0;
    sec = 0;
    min = 0;

}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::TimerSlot()
{
    ms++;
    if(ms >= 1000)
    {
        ms = 0;
        sec++;
    }
    if(sec >= 60)
    {
        sec = 0;
        min = 1;
    }

}


//Шаг 1:Выбор алгоритма и задние ему условий
void MainWindow::StartVetvey()
{
    ui->stackedWidget->setCurrentIndex(1);
    ui->btn_matrix->setEnabled(true);
    ui->spinBox_matrix->setEnabled(true);
    ui->spinBox_Min->setEnabled(true);
    ui->spinBox_Max->setEnabled(true);
}
void MainWindow::StartAnts()
{
    ui->stackedWidget->setCurrentIndex(2);
    ui->btn_matrix->setEnabled(true);
    ui->spinBox_matrix->setEnabled(true);
    ui->spinBox_Min->setEnabled(true);
    ui->spinBox_Max->setEnabled(true);
}
void MainWindow::StartOtjik()
{
    ui->stackedWidget->setCurrentIndex(3);
    ui->btn_matrix->setEnabled(true);
    ui->spinBox_matrix->setEnabled(true);
    ui->spinBox_Min->setEnabled(true);
    ui->spinBox_Max->setEnabled(true);
}
void MainWindow::StartJadny()
{
    ui->stackedWidget->setCurrentIndex(4);
    ui->btn_matrix->setEnabled(true);
    ui->spinBox_matrix->setEnabled(true);
    ui->spinBox_Min->setEnabled(true);
    ui->spinBox_Max->setEnabled(true);
}
void MainWindow::StartGenetik()
{
    ui->stackedWidget->setCurrentIndex(5);
    ui->btn_matrix->setEnabled(true);
    ui->spinBox_matrix->setEnabled(true);
    ui->spinBox_Min->setEnabled(true);
    ui->spinBox_Max->setEnabled(true);
}

void MainWindow::StartNeuro()
{
    ui->stackedWidget->setCurrentIndex(6);
    ui->btn_matrix->setEnabled(true);
    ui->spinBox_matrix->setEnabled(true);
    ui->spinBox_Min->setEnabled(true);
    ui->spinBox_Max->setEnabled(true);
}

//Шаг 1:Выбор алгоритма и задние ему условий

//Генерация матрицы расстояний
void MainWindow::GenerateMatrix()
{
    ui->btn_solve->setEnabled(true);

    int CountCity = ui->spinBox_matrix->value();
    int MinDist = ui->spinBox_Min->value();
    int MaxDist = ui->spinBox_Max->value();

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(MinDist, MaxDist);

    std::vector<std::vector<double>> DistanceGraf(CountCity,std::vector<double>(CountCity, 0));

    // Генерируем симметричную матрицу
    for (int i = 0; i < CountCity; i++) {
        for (int j = i + 1; j < CountCity; j++) {
            double distance = dis(gen); // Генерируем случайное расстояние
            DistanceGraf[i][j] = distance;
            DistanceGraf[j][i] = distance; // Симметричное значение
        }
    }

    DistanceMatrix.clear();
    DistanceMatrix = DistanceGraf;

    /*for (int i = 0; i < CountCity; i++) {
        for (int j = i + 1; j < CountCity; j++) {
            qDebug() << DistanceGraf[i][j]<< " ";
        }
    }*/
}
//Генерация матрицы расстояний

//Кнопка провести эксперимент
void MainWindow::Solve()
{

    //Ветвей и границ
    if(ui->radiobtn_vetvey->isChecked()){
        QElapsedTimer Timer;
        Timer.start();
        VetveyAndGranits::Solution result = VetveyAndGranits::solve(DistanceMatrix);
        qDebug() << Timer.elapsed();
        ui->lineEdit_time->setText(QString::number(Timer.elapsed()/1000/60) + " : " + QString::number(Timer.elapsed()/1000 - 60*(Timer.elapsed()/1000/60)) + " : " + (QString::number(Timer.elapsed() - 1000*(Timer.elapsed()/1000) )));

        ui->lineEdit_cost->setText(QString::number(result.cost));
        ui->lineEdit_name->setText("Метод Ветвей и Границ");
        ui->lineEdit_size->setText(QString::number(ui->spinBox_matrix->value()));
    }

    //Муравьиный алгоритм
    if(ui->radiobtn_ants->isChecked()){
        QElapsedTimer Timer;
        Timer.start();
        AntAlgorithm ant(DistanceMatrix, ui->antCount->value(), ui->IterCount->value(), ui->AntP->value(), ui->AntA->value(), ui->AntB->value(), ui->AntEliteCount->value(), ui->AntElitePherom->value());
        auto result = ant.solve();
        qDebug() << Timer.elapsed();
        ui->lineEdit_time->setText(QString::number(Timer.elapsed()/1000/60) + " : " + QString::number(Timer.elapsed()/1000) + " : " + (QString::number(Timer.elapsed() - 1000*(Timer.elapsed()/1000) )));


        ui->lineEdit_name->setText("Муравьиный алгоритм");
        ui->lineEdit_size->setText(QString::number(ui->spinBox_matrix->value()));
        ui->lineEdit_cost->setText(QString::number(result.distance));

        //qDebug() << ui->antCount->value() << ui->IterCount->value() << ui->AntP->value() << ui->AntA->value() << ui->AntB->value()<< ui->AntEliteCount->value()<< ui->AntElitePherom->value();
    }

    //Алгоритм отжига
    if(ui->radiobtn_otjik->isChecked()){
        QElapsedTimer Timer;
        Timer.start();
        AlgorithmOtjick otj(DistanceMatrix, ui->StartTemp->value(), ui->EndTemp->value(), ui->CoolRate->value(), ui->Otjick_IterCount->value());
        auto result = otj.solve();
        qDebug() << Timer.elapsed();
        ui->lineEdit_time->setText(QString::number(Timer.elapsed()/1000/60) + " : " + QString::number(Timer.elapsed()/1000) + " : " + (QString::number(Timer.elapsed() - 1000*(Timer.elapsed()/1000) )));


        ui->lineEdit_name->setText("Алгоритм Отжига");
        ui->lineEdit_size->setText(QString::number(ui->spinBox_matrix->value()));
        ui->lineEdit_cost->setText(QString::number(result.distance));

        //qDebug() << ui->StartTemp->value() << ui->EndTemp->value() << ui->CoolRate->value() << ui->Otjick_IterCount->value();
    }

    //Жадный алгоритм
    if(ui->radiobtn_jadny->isChecked()){
        QElapsedTimer Timer;
        Timer.start();
        JadnyAlgorithm jadny (DistanceMatrix);
        auto result = jadny.solve(0);
        qDebug() << Timer.elapsed();
        ui->lineEdit_time->setText(QString::number(Timer.elapsed()/1000/60) + " : " + QString::number(Timer.elapsed()/1000) + " : " + (QString::number(Timer.elapsed() - 1000*(Timer.elapsed()/1000) )));


        ui->lineEdit_name->setText("Жадный алгоритм");
        ui->lineEdit_size->setText(QString::number(ui->spinBox_matrix->value()));
        ui->lineEdit_cost->setText(QString::number(result.totalDistance));
    }

    //Генетический алгоритм
    if(ui->radiobtn_genetik->isChecked()){
        QElapsedTimer Timer;
        Timer.start();
        GeneticAlgorithm gen(DistanceMatrix, ui->PopulationSize->value(), ui->GenerationSize->value(), ui->MutationVer->value());
        std::vector <int> result = gen.solve();
        qDebug() << Timer.elapsed();
        ui->lineEdit_time->setText(QString::number(Timer.elapsed()/1000/60) + " : " + QString::number(Timer.elapsed()/1000) + " : " + (QString::number(Timer.elapsed() - 1000*(Timer.elapsed()/1000) )));


        ui->lineEdit_name->setText("Генетический алгоритм");
        ui->lineEdit_size->setText(QString::number(ui->spinBox_matrix->value()));
        ui->lineEdit_cost->setText(QString::number(Distance(result, DistanceMatrix)));

        //qDebug() <<  ui->PopulationSize->value() << ui->GenerationSize->value() << ui->MutationVer->value();
    }

    //Алгоритм упругой нейросети
    if(ui->radiobtn_neuro->isChecked()){
        QElapsedTimer Timer;
        Timer.start();
        NeuroAlgorithm solver(DistanceMatrix, ui->Size_neuro->value(), ui->K_uprug->value(), ui->alfa_neuro->value(), ui->beta_neuro->value(), ui->Count_iter->value(), ui->min_alfa->value());
        std::vector<int> route = solver.solve();
        auto result = solver.calculateRouteLength(route);
        qDebug() << Timer.elapsed();
        ui->lineEdit_time->setText(QString::number(Timer.elapsed()/1000/60) + " : " + QString::number(Timer.elapsed()/1000) + " : " + (QString::number(Timer.elapsed() - 1000*(Timer.elapsed()/1000) )));


        ui->lineEdit_name->setText("Алгоритм упругой нейросети");
        ui->lineEdit_size->setText(QString::number(ui->spinBox_matrix->value()));
        ui->lineEdit_cost->setText(QString::number(result));
    }

}
//Кнопка провести эксперимент










