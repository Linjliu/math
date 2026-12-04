#include "MathCalculator.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
	// 绘图区域的宽高（字符画布）
	// Width and height of the drawing area (character canvas)
	constexpr int GRAPH_WIDTH = 81;
	constexpr int GRAPH_HEIGHT = 25;
	// 浮点比较的最小误差，避免浮点数精度问题
	// Minimum error for floating - point comparison to avoid floating - point precision issues
	const long double EPS = 1e-12L;
	// 高精度圆周率 
	// High-precision pi
	constexpr long double PI_VALUE = 3.141592653589793238462643383279502884L; 

	// 读取一个长双精度数字 
	// Read a long double number
	// prompt：提示文字；value：读到的数字存到这里
	// prompt: prompt text; value: store the read number here
	// 返回 true = 读取成功；false = 用户输入了 EOF（结束输入）
	// Return true = read successfully; false = the user entered EOF (end of input)
	bool readNumber(const char* prompt, long double& value)
	{
		while (true)
		{
			std::cout << prompt;
			if (std::cin >> value)
			{
				if (std::isfinite(value))
				{ 
					return true;
				}
				std::cout << "Please enter a finite number.\n";
			}
		
			else
			{
				if (std::cin.eof())
				{
					return false;
				}
				std::cout << "Invalid input. Please enter a number.\n";
				std::cin.clear();
				std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
			}
		} 
	}

	// 读取用户的菜单选项，范围 0~6 
	// Read the user's menu selection, ranging from 0 to 6
	// choice：保存读到的选项 
	// Save the read options
	// 返回 true = 成功；false = EOF 
	// Return true = success; false = EOF
	bool readChoice(int& choice)
	{
		while (true)
		{
			std::cout << "\n Choose an option (0-6):";
			if (std::cin >> choice)
			{
				if (choice >= 0 && choice <= 6)
				{
					return true;
				}
				std::cout << "Please choose a number from 0 to 6.\n";
			}
			else
			{
				if (std::cin.eof())
				{
					return false;
				}
				std::cout << "Invalid input. Please enter a number.\n";
				std::cin.clear();
				std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
			}
		}
	}
	// 打印一个长双精度数字，保留12位有效数字
	//Print a long double-precision number, retaining 12 significant digits
	void printValue(long double value)
	{
		std::cout << std::setprecision(12) << value;
	}

	void printMenu() 
	{
		std::cout << "\nMenu:\n"
			<< "  1 - Function properties and range\n"
			<< "  2 - Roots and sign intervals\n"
			<< "  3 - Limit, derivative, and tangent at a point\n"
			<< "  4 - Rolle and Lagrange mean value theorem\n"
			<< "  5 - Integrals, area, volume, and arc length\n"
			<< "  6 - Draw the graph\n"
			<< "  0 - Exit\n";
	}
	// 对 x 求导：
	// Differentiate with respect to x:
	long double volumePrimitive(long double a, long double b, long double c, long double x)
	{
		// 积分结果：(a/5)x^5 + (b/2)x^4 + (2*a*c/3)x^3 + b*c*x^2 + c*c*x
		//Integration Result: (a/5)x^5 + (b/2)x^4 + (2*a*c/3)x^3 + b*c*x^2 + c*c*x
		return (a * a) * x * x * x * x * x / 5.0L + (a * b) * x * x * x * x / 2.0L  
			+ (b * b + 2.0L * a * c) * x * x * x / 3.0L + (b * c) * x * x + c * c * x;
	}
}
// 构造函数：把传入的 a b c 赋值给类成员 A、B、C
// Constructor: assign the passed-in a, b, c to the class members A, B, C
MathCalculator::MathCalculator(long double a, long double b, long double c) 
	: A(a), B(b), C(c)
{
}
// 求函数值 Find the function value f(x) = A*x² + B*x + C
long double MathCalculator::functionValue(long double x) const
{
	return (A * x + B) * x + C;
}
// 求原函数（不定积分）：∫ f(x) dx = A/3*x³ + B/2*x² + C*x
// Find the antiderivative (indefinite integral)
long double MathCalculator::antiderivative(long double x) const
{
	return A * x * x * x / 3.0L + B * x * x / 2.0L + C * x;
}

void MathCalculator::showOverview() const
{
	std::cout << "\n=== Function overview ===\n";
	std::cout << "f(x) = ("; printValue(A); std::cout << ")x^2 + (";
	printValue(B); std::cout << ")x + ("; printValue(C); std::cout << ")\n";
	std::cout << "Domain: all real numbers.\n";
	std::cout << "Continuous and differentiable for every real x.\n";
	// 判断 A 是否接近 0（用误差 EPS，避免浮点数直接 ==）
	// Determine whether A is close to 0 
	// (use the tolerance EPS to avoid direct equality check for floating-point numbers)
	if (std::fabsl(A) <= EPS)
	{
		if (std::fabsl(B) <= EPS)
		{
			std::cout << "This is a constant function, not a genuine quadratic.\n";
			std::cout << "Range: {"; printValue(C); std::cout << "}.\n";
			std::cout << "Bounded above and below; every positive real number is a period.\n";
			std::cout << (C == 0.0L ? "it is odd.\m" : "it is neither even nor odd.\n");
		}
		else
		{
			std::cout << "This is a constant function, not a genuine quadratic.\n";
			std::cout << "Range: {"; printValue(C); std::cout << "}.\n";
			std::cout << "Bounded above and below; every positive real number is a period.\n";
			std::cout << (C == 0.0L ? "it is odd.\n" : "it is neither even nor odd.\n");
		}
		std::cout << "second derivaative: 0.\n"; // 二阶导数是 0 -> The second derivative is 0
		return;
	}
	// 求顶点横坐标：x = -B / (2*A)
	// Find the abscissa of the vertex: x = -B / (2*A)
	const long double vertexX = -B / (2.0L * A);
	// 求顶点纵坐标：把 vertexX 代入函数算出 y
	// Find the y-coordinate of the vertex: substitute vertexX into the function to calculate y
	const long double vertexY = functionValue(vertexX);

	std::cout << "Opening: " << (A > 0.0L ? "upward.\n" : "downward.\m");
	std::cout << "Axis of symmetry: x = "; printValue(vertexX); std::cout << "\n";
	std::cout << "vertex: ("; printValue(vertexX); std::cout << ","; printValue(vertexY); 
	std::cout << ")\n";
	std::cout << "Vertex form: f(x) = A(x - h)^2 + k, where h = ";
	printValue(vertexX); std::cout << " and k = "; printValue(vertexY); std::cout << ".\n";

	if (A > 0.0L)// up
	{
		std::cout << "Range: ["; printValue(vertexY); std::cout << ", +infinity).\n";
		std::cout << "Global minimum: "; printValue(vertexY); std::cout << " at x = ";
		printValue(vertexX); std::cout << ". No global maximum.\n";
		std::cout << "Decreasing on (-infinity, vertex x], increasing on [vertex x, +infinity).\n";
		std::cout << "Concave upward everywhere; bounded below, unbounded above.\n";
	}
	else // down
	{
		std::cout << "Range: (-infinity, "; printValue(vertexY); std::cout << "].\n";
		std::cout << "Global maximum: "; printValue(vertexY); std::cout << " at x = ";
		printValue(vertexX); std::cout << ". No global minimum.\n";
		std::cout << "Increasing on (-infinity, vertex x], decreasing on [vertex x, +infinity).\n";
		std::cout << "Concave downward everywhere; bounded above, unbounded below.\n";
	}

	std::cout << "Second derivative: f''(x) = 2A = "; printValue(2.0L * A);
	std::cout << ". No inflection point.\n";
	std::cout << "Period: none.\n";
	std::cout << (B == 0.0L ? "Even function (symmetric about the y-axis).\n"
		: "Neither even nor odd.\n");
}
// 求根、截距、正负区间 
// Root-finding, intercepts, positive and negative intervals
void MathCalculator::showRootsAndSign() const
{
	std::cout << "\n=== Roots, intercepts, and sign ===\n";
	std::cout << "y-intercept: (0, "; printValue(C); std::cout << ").\n";

	if (std::fabsl(A) <= EPS)
	{
		if (std::fabsl(B) <= EPS)
		{
			if (std::fabsl(C) <= EPS)
				std::cout << "Every real number is a root; f(x) = 0 everywhere.\n";
			else
				std::cout << "No real roots; the function has the constant sign of C.\n";
		}
		else
		{
			const long double root = -C / B;
			std::cout << "One root: x = "; printValue(root); std::cout << ".\n";
			std::cout << "Sign changes at this root; the slope is B.\n";
		}
		return;
	}
	// 二次函数：判别式 Δ = B² - 4AC
	// Quadratic function: discriminant Δ = B² − 4AC
	const long double discriminant = B * B - 4.0L * A * C;
	std::cout << "Discriminant: D = B^2 - 4AC = "; printValue(discriminant);
	std::cout << "\n";
	// 判别式小于 0，没有实根
	// The discriminant is less than 0, so there are no real roots.
	if (discriminant < 0.0L)
	{
		std::cout << "No real roots. f(x) is always "
			<< (A > 0.0L ? "positive" : "negative") << ".\n";
		return;
	}

	long double root1; // 存第一个与第二个根
	long double root2; // Save the first and second roots

	if (std::fabsl(discriminant) <= EPS)
	{
		root1 = -B / (2.0L * A);
		root2 = root1;
		std::cout << "One repeated real root: x = "; printValue(root1); std::cout << ".\n";
		std::cout << "The graph touches the x-axis but does not cross it.\n";
		std::cout << "f(x) is " << (A > 0.0L ? "nonnegative" : "nonpositive") << ".\n";
		return;
	}
	// 这一段是为了减少“两个根相差很大”时的精度抵消误差
	// 用韦达定理的技巧求根，避免大数相减
	// This form reduces cancellation when one root is much smaller than the other.
	const long double q = -0.5L * (B + std::copysign(std::sqrt(discriminant), B));
	if (std::fabsl(q) <= EPS)
	{
		root1 = (-B - std::sqrt(discriminant)) / (2.0L * A);
		root2 = (-B + std::sqrt(discriminant)) / (2.0L * A);
	}
	else
	{
		root1 = q / A;
		root2 = C / q;
	}
	if (root2 < root1) std::swap(root1, root2);

	std::cout << "Two real roots: x1 = "; printValue(root1);
	std::cout << ", x2 = "; printValue(root2); std::cout << ".\n";
	std::cout << "Sign: " << (A > 0.0L ? "positive" : "negative") << " outside the roots and " 
		<< (A > 0.0L ? "negative" : "positive") << " between them.\n";
}
// 在点 x 处：极限、导数、切线
// At point x: limit, derivative, tangent line
void MathCalculator::showAtPoint(long double x) const
{
	std::cout << "\n=== Limit and derivatives at x = "; printValue(x); std::cout << " ===\n";
	const long double y = functionValue(x);
	const long double slope = 2.0L * A * x + B;

	std::cout << "f(x) = "; printValue(y); std::cout << "\n";
	std::cout << "Because polynomials are continuous, lim f(t) as t -> x = f(x) = ";
	printValue(y); std::cout << ".\n";
	std::cout << "f'(x) = 2Ax + B = "; printValue(slope); std::cout << "\n";
	std::cout << "From the definition: [f(x+h)-f(x)]/h = 2Ax + Ah + B;\n";
	std::cout << "letting h approach 0 gives f'(x) = 2Ax + B.\n";
	std::cout << "f''(x) = 2A = "; printValue(2.0L * A); std::cout << "\n";
	std::cout << "Tangent line: y = "; printValue(y); std::cout << " + ";
	printValue(slope); std::cout << "(t - "; printValue(x); std::cout << ").\n";
	std::cout << "Differential at x: dy = "; printValue(slope); std::cout << " dx.\n";

	if (A > 0.0L)
		std::cout << "Limit at both +infinity and -infinity: +infinity.\n";

	else if (A < 0.0L)
		std::cout << "Limit at both +infinity and -infinity: -infinity.\n";

	else if (B > 0.0L)
		std::cout << "Limit at +infinity: +infinity; at -infinity: -infinity.\n";

	else if (B < 0.0L)
		std::cout << "Limit at +infinity: -infinity; at -infinity: +infinity.\n";
	else
	{
		std::cout << "Limit at both infinities: "; printValue(C); std::cout << ".\n";
	}
}
// 展示罗尔定理、拉格朗日中值定理
// Present Rolle's Theorem and Lagrange's Mean Value Theorem
void MathCalculator::showMeanValueTheorem(long double left, long double right) const
{
	std::cout << "\n=== Rolle and Lagrange mean value theorem ===\n";
	if (std::fabsl(right - left) < EPS)
	{
		std::cout << "The interval endpoints must be different.\n";
		return;
	}

	const long double fLeft = functionValue(left);
	const long double fRight = functionValue(right);
	const long double c = (left + right) / 2.0L;
	const long double secantSlope = (fRight - fLeft) / (right - left);

	std::cout << "A polynomial is continuous on [u,v] and differentiable on (u,v),\n";
	std::cout << "so the Lagrange mean value theorem applies.\n";
	std::cout << "Secant slope = "; printValue(secantSlope); std::cout << ".\n";
	std::cout << "For a quadratic, f'(c) equals the secant slope at c = (u+v)/2 = ";
	printValue(c); std::cout << ".\n";

	if (std::fabsl(fRight - fLeft) < EPS)
	{
		std::cout << "Since f(u) = f(v), Rolle's theorem applies; f'(c) = 0.\n";
	}
	else
	{
		std::cout << "Since f(u) != f(v), Rolle's theorem does not apply to this interval.\n";
	}
}
// 积分、面积等几何量
// Geometric quantities such as integrals and areas
void MathCalculator::showIntegrals(long double left, long double right) const
{
	std::cout << "\n=== Integrals and geometric quantities ===\n";
	const long double signedIntegral = antiderivative(right) - antiderivative(left);
	// 保证 low ≤ high，方便后面判断根在不在区间内
	// Ensure low ≤ high to facilitate subsequent checks for whether the root lies within the interval.
	const long double low = std::min(left, right);
	const long double high = std::max(left, right);

	std::cout << "An antiderivative is F(x) = (A/3)x^3 + (B/2)x^2 + Cx + K.\n";
	std::cout << "Signed integral from u to v = "; printValue(signedIntegral); std::cout << ".\n";

	std::vector<long double> cuts{ low, high };
	if (std::fabsl(A) > EPS)
	{
		const long double d = B * B - 4.0L * A * C;
		if (d >= 0.0L)
		{
			long double r1, r2;
			if (std::fabsl(d) <= EPS)
			{
				r1 = r2 = -B / (2.0L * A);
			}
			// 两个不同实根，同样用防抵消的求根写法
			// Two distinct real roots, also using the root-finding formula that avoids cancellation.
			else 
			{
				const long double q = -0.5L * (B + std::copysign(std::sqrt(d), B));
				if (std::fabsl(q) <= EPS)
					r1 = (-B - std::sqrt(d)) / (2.0L * A), r2 = (-B + std::sqrt(d)) / (2.0L * A);
				else
					r1 = q / A, r2 = C / q;
			}
			if (r1 > low && r1 < high) cuts.push_back(r1);
			if (r2 > low && r2 < high && r2 != r1) cuts.push_back(r2);
		}
	}
	else if (std::fabsl(B) > EPS)
	{
		const long double root = -C / B;
		// 根在区间内部就加入切分点
		// Add the split point if the root lies inside the interval.
		if (root > low && root < high) cuts.push_back(root);
	}

	std::sort(cuts.begin(), cuts.end());
	long double geometricArea = 0.0L;
	// 逐段计算：每一段取绝对值再累加
	// Calculate segment by segment: take the absolute value of each segment and sum them up.
	for (std::size_t i = 1; i < cuts.size(); ++i)
	{
		geometricArea += std::fabs(antiderivative(cuts[i]) - antiderivative(cuts[i - 1]));
	}
	std::cout << "Geometric area between the graph and x-axis = ";
	printValue(geometricArea); std::cout << ".\n";
	// 旋转体体积：圆盘法，绕 x 轴旋转
	// Volume of a solid of revolution: disk method, rotation about the x-axis
	const long double volume = PI_VALUE * (volumePrimitive(A, B, C, right) - volumePrimitive(A, B, C, left));
	std::cout << "Volume when the signed graph segment is revolved around x-axis (disk method) = ";
	printValue(std::fabs(volume)); std::cout << ".\n";
	// 弧长的原函数（lambda 表达式，存起来）
	// Antiderivative of arc length (lambda expression, to be stored)
	const auto arcPrimitive = [this](long double x) -> long double
	{
			if (std::fabsl(A) <= EPS)
			{
				return x * std::sqrt(1.0L + B * B);
			}
		const long double u = 2.0L * A * x + B;
		// 弧长原函数公式：(u·√(1+u²) + asinh(u)) / (4A)
		// Arc length antiderivative formula:
		return (u * std::sqrt(1.0L + u * u) + std::asinh(u)) / (4.0L * A);
	};
	const long double arcLength = std::fabs(arcPrimitive(right) - arcPrimitive(left));
	std::cout << "Arc length of the graph segment = "; printValue(arcLength); std::cout << ".\n";
	std::cout << "These decimal outputs use floating-point arithmetic.\n";
}
// 在终端字符画里画出函数图像
// Plot function graphs in terminal ASCII art
void MathCalculator::showGraph(long double xMin, long double xMax) const
{
	if (std::fabsl(xMax - xMin) < EPS)
	{
		std::cout << "Graph range must have different endpoints.\n";
		return;
	}
	if (xMax < xMin) std::swap(xMin, xMax);

	long double yMin = std::min(functionValue(xMin), functionValue(xMax));
	long double yMax = std::max(functionValue(xMin), functionValue(xMax));
	const long double vertexX = (std::fabsl(A) <= EPS) ? xMin - 1.0L : -B / (2.0L * A);
	if (std::fabsl(A) > EPS && vertexX >= xMin && vertexX <= xMax)
	{
		const long double vertexY = functionValue(vertexX);
		yMin = std::min(yMin, vertexY);
		yMax = std::max(yMax, vertexY);
	}
	yMin = std::min(yMin, 0.0L);
	yMax = std::max(yMax, 0.0L);
	if (std::fabsl(yMax - yMin) < EPS) { yMin -= 1.0L; yMax += 1.0L; }
	const long double padding = (yMax - yMin) * 0.08L;
	yMin -= padding;
	yMax += padding;

	char graph[GRAPH_HEIGHT][GRAPH_WIDTH];
	// 先把整个画布全部填上空格
	// Fill the entire canvas with spaces first.
	for (int row = 0; row < GRAPH_HEIGHT; ++row)
		for (int col = 0; col < GRAPH_WIDTH; ++col) graph[row][col] = ' ';

	const bool hasXAxis = yMin <= 0.0L && yMax >= 0.0L;
	const bool hasYAxis = xMin <= 0.0L && xMax >= 0.0L;
	int xAxisRow = -1;
	int yAxisCol = -1;
	if (hasXAxis)
	{
		xAxisRow = static_cast<int>(std::round((yMax - 0.0L) / (yMax - yMin) * (GRAPH_HEIGHT - 1)));
		for (int col = 0; col < GRAPH_WIDTH; ++col) graph[xAxisRow][col] = '-';
	}
	if (hasYAxis)
	{
		yAxisCol = static_cast<int>(std::round((-xMin / (xMax - xMin)) * (GRAPH_WIDTH - 1)));
		for (int row = 0; row < GRAPH_HEIGHT; ++row) graph[row][yAxisCol] = '|';
	}
	if (hasXAxis && hasYAxis) graph[xAxisRow][yAxisCol] = '+';

	for (int col = 0; col < GRAPH_WIDTH; ++col)
	{
		const long double x = xMin + (xMax - xMin) * col / (GRAPH_WIDTH - 1);
		const long double y = functionValue(x);
		if (std::isfinite(y) && y >= yMin && y <= yMax)
		{
			const int row = static_cast<int>(std::round((yMax - y) / (yMax - yMin) * (GRAPH_HEIGHT - 1)));
			graph[row][col] = '*';
		}
	}
	// 如果顶点落在绘图区间内，把顶点的 y 也纳入范围
	// If a vertex falls within the plotting interval, include its y value in the range as well.
	if (std::fabsl(A) > EPS && vertexX >= xMin && vertexX <= xMax)
	{

		const long double vertexY = functionValue(vertexX);

		// 顶点的 y 也要在显示范围内
		if (vertexY >= yMin && vertexY <= yMax)
		{
			const long double vertexY = functionValue(vertexX);
			const int col = static_cast<int>(std::round((vertexX - xMin) / (xMax - xMin) * (GRAPH_WIDTH - 1)));
			const int row = static_cast<int>(std::round((yMax - vertexY) / (yMax - yMin) * (GRAPH_HEIGHT - 1)));
			graph[row][col] = 'V';
		}
	}

	std::cout << "\nGraph (* = function, V = vertex, + = axes)\n";
	// 一行一行打印字符画布
	// Print the character canvas line by line
	for (int row = 0; row < GRAPH_HEIGHT; ++row)
	{
		for (int col = 0; col < GRAPH_WIDTH; ++col) std::cout << graph[row][col];
		std::cout << '\n';
	}
	std::cout << "x range: ["; printValue(xMin); std::cout << ", "; printValue(xMax);
	std::cout << "]; y range: ["; printValue(yMin); std::cout << ", "; printValue(yMax); std::cout << "]\n";
}
// 程序主循环：显示菜单，等待用户选择
// Main program loop: display the menu and wait for user selection
void MathCalculator::run() const
{
	showOverview();
	printMenu();
	int choice;
	while (readChoice(choice))
	{
		if (choice == 0) break;
		if (choice == 1) showOverview();
		else if (choice == 2) showRootsAndSign();
		else if (choice == 3)
		{
			long double x;
			if (!readNumber("Enter x0: ", x)) break;
			showAtPoint(x);
		}
		else if (choice == 4)
		{
			long double u, v;
			if (!readNumber("Enter interval start u: ", u) ||
				!readNumber("Enter interval end v: ", v)) break;
			showMeanValueTheorem(u, v);
		}
		else if (choice == 5)
		{
			long double u, v;
			if (!readNumber("Enter lower bound u: ", u) ||
				!readNumber("Enter upper bound v: ", v)) break;
			showIntegrals(u, v);
		}
		else if (choice == 6)
		{
			long double minX, maxX;
			if (!readNumber("Enter graph x minimum: ", minX) ||
				!readNumber("Enter graph x maximum: ", maxX)) break;
			showGraph(minX, maxX);
		}
		// 操作完再打印一次菜单，等待下一次选择
		// Print the menu again after the operation and wait for the next selection.
		printMenu(); 
	}
}
