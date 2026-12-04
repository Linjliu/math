#include "MathCalculator.h"
#include <cmath>
#include <iostream>
#include <limits>

namespace
{
    // 读取一个系数（A / B / C）
    // Read a coefficient (A / B / C)
    // name：提示里显示的名字；value：存读到的值
    // name: the name displayed in the prompt; value: stores the read value
    // 返回 true = 成功；false = 读到 EOF 
    // Return true = success; false = EOF encountered
    bool readCoefficient(const char* name, long double& value)
    {
        while (true)
        {
            std::cout << "Enter " << name << ": ";
            if (std::cin >> value)
            {
                if (std::isfinite(value)) return true;
                std::cout << "Please enter a finite number.\n";
            }
            else
            {
                if (std::cin.eof()) return false;
                std::cout << "That is not a number. Please try again.\n";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }
    }
}
int main()
{
    std::cout << "Quadratic Function Study Tool\n";
    std::cout << "Enter f(x) = Ax^2 + Bx + C.\n";
    std::cout << "Example: f(x) = x^2 - 1 means A=1, B=0, C=-1.\n";
    std::cout << "If A = 0, the program will also handle the resulting linear or constant function.\n\n";

    long double a, b, c;

    if (!readCoefficient("A", a) || !readCoefficient("B", b) || !readCoefficient("C", c))
    {
        std::cout << "Input ended.\n";
        return 1;
    }

    MathCalculator calculator(a, b, c);
    calculator.run();

    return 0;
}