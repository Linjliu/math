#ifndef MATH_CAKCULAYOR_H
#define MATH_CAKCULAYOR_H

// 定义二次函数计算器类 Define the quadratic function calculator class
class MathCalculator
{
private:
	long double A;
	long double B;
	long double C;
	// 下面这些是内部辅助函数，只给类自己用
	// These are internal helper functions for the class's own use only
	long double functionValue(long double x) const;
	long double antiderivative(long double x) const;

	void showOverview() const;
	void showRootsAndSign() const;
	void showAtPoint(long double x) const;
	void showMeanValueTheorem(long double left, long double right) const;
	void showIntegrals(long double left, long double right) const;
	void showGraph(long double xMin, long double xMax) const;

public:
	// 构造函数：传入 a b c，初始化 A、B、C
	//Constructor: takes a, b, c as inputs and initializes A, B, C
	MathCalculator(long double a, long double b, long double c);
	void run() const;
};

#endif // !MATH_CAKCULAYOR_H