#include <cmath>
#include <iomanip>
#include <iostream>

const int WIDTH = 61;
const int HEIGHT = 21;

const double X_MIN = -5.0;
const double X_MAX = 5.0;
const double Y_MIN = -5.0;
const double Y_MAX = 5.0;

double functionValue(double A, double B, double C, double x)
{
    return A * x * x + B * x + C;
}

void plotPoint(char graph[HEIGHT][WIDTH], double x, double y, char symbol)
{
    if (!std::isfinite(x) || !std::isfinite(y))
    {
        return;
    }

    if (x < X_MIN || x > X_MAX || y < Y_MIN || y > Y_MAX)
    {
        return;
    }

    int column = static_cast<int>(
        std::round((x - X_MIN) / (X_MAX - X_MIN) * (WIDTH - 1))
        );

    int row = static_cast<int>(
        std::round((Y_MAX - y) / (Y_MAX - Y_MIN) * (HEIGHT - 1))
        );

    graph[row][column] = symbol;
}

int main()
{
    double A, B, C;
    double x0;

    std::cout << "This program supports f(x) = A*x^2 + B*x + C.\n";
    std::cout << "Enter A, B, and C: ";

    if (!(std::cin >> A >> B >> C))
    {
        std::cout << "Input error.\n";
        return 1;
    }

    std::cout << "Enter the x value to study: ";

    if (!(std::cin >> x0))
    {
        std::cout << "Input error.\n";
        return 1;
    }

    if (!std::isfinite(A) || !std::isfinite(B) ||
        !std::isfinite(C) || !std::isfinite(x0))
    {
        std::cout << "Please enter finite numbers.\n";
        return 1;
    }

    // 在 x0 处的函数值
    double y0 = functionValue(A, B, C, x0);

    // f'(x) = 2Ax + B
    double slope = 2.0 * A * x0 + B;

    // 多项式在 x0 处连续，所以 lim(x->x0) f(x) = f(x0)
    double limit = y0;

    // 切线方程：y = y0 + slope * (x - x0)
    char graph[HEIGHT][WIDTH];

    for (int row = 0; row < HEIGHT; ++row)
    {
        for (int column = 0; column < WIDTH; ++column)
        {
            graph[row][column] = ' ';
        }
    }

    // 先画坐标轴
    int xAxisRow = static_cast<int>(
        std::round((Y_MAX - 0.0) / (Y_MAX - Y_MIN) * (HEIGHT - 1))
        );

    int yAxisColumn = static_cast<int>(
        std::round((0.0 - X_MIN) / (X_MAX - X_MIN) * (WIDTH - 1))
        );

    for (int column = 0; column < WIDTH; ++column)
    {
        graph[xAxisRow][column] = '-';
    }

    for (int row = 0; row < HEIGHT; ++row)
    {
        graph[row][yAxisColumn] = '|';
    }

    graph[xAxisRow][yAxisColumn] = '+';

    // 画函数曲线和切线
    for (int column = 0; column < WIDTH; ++column)
    {
        double x = X_MIN +
            (X_MAX - X_MIN) * column / (WIDTH - 1);

        double functionY = functionValue(A, B, C, x);
        double tangentY = y0 + slope * (x - x0);

        plotPoint(graph, x, functionY, '*');
        plotPoint(graph, x, tangentY, ':');
    }

    // 标记切点
    plotPoint(graph, x0, y0, 'O');

    std::cout << "\nFunction graph:\n";

    for (int row = 0; row < HEIGHT; ++row)
    {
        for (int column = 0; column < WIDTH; ++column)
        {
            std::cout << graph[row][column];
        }
        std::cout << '\n';
    }

    std::cout << "\nLegend: * function, : tangent, O point, + axes\n";

    std::cout << std::fixed << std::setprecision(4);
    std::cout << "\nf(" << x0 << ") = " << y0 << '\n';
    std::cout << "f'(" << x0 << ") = " << slope << '\n';
    std::cout << "Tangent: y = " << y0
        << " + " << slope << " * (x - " << x0 << ")\n";
    std::cout << "Limit as x approaches " << x0
        << " = " << limit << '\n';

    std::cout << "\nReason: a polynomial is continuous at every real number,\n";
    std::cout << "so its limit at x0 equals its function value f(x0).\n";

    return 0;
}