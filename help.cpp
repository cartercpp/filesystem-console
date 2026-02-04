#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
#include <functional>
#include <algorithm>
#include <ranges>
#include <filesystem>
#include <cctype>
#include <cstddef>

void Display(const std::filesystem::path& path, std::size_t leadingSpaces) noexcept
{
	if (leadingSpaces > 0)
	{
		if (std::filesystem::is_directory(path))
			std::cout << std::string(leadingSpaces - 1, '-') << "> ";
		else
			std::cout << std::string(leadingSpaces, ' ');
	}

	std::cout << path.filename().string() << '\n';

	if (std::filesystem::is_directory(path))
		for (const auto& entry : std::filesystem::directory_iterator{ path })
			Display(entry, leadingSpaces + 4);
}

std::vector<std::filesystem::path> GetAllChildren(const std::filesystem::path& head) noexcept
{
	std::vector<std::filesystem::path> output;

	std::function<void(const std::filesystem::path&)> func = [&](const std::filesystem::path& path) {
		output.push_back(path);

		if (std::filesystem::is_directory(path))
			for (const auto& entry : std::filesystem::directory_iterator{ path })
				func(entry);
	};

	func(head);

	return output;
}

void Strip(std::string& strRef) noexcept
{
	const char* delimiters = " \t\n";

	const std::size_t start = strRef.find_first_not_of(delimiters);
	if (start == std::string::npos)
	{
		strRef.clear();
		return;
	}

	const std::size_t end = strRef.find_last_not_of(delimiters);

	strRef.erase(end + 1);
	strRef.erase(0, start);
}

std::vector<std::string> Split(std::string_view str, char delimiter) noexcept
{
	const char* delimiters = " \t\n";

	std::vector<std::string> output;
	
	auto r = str | std::views::split(delimiter);
	output.reserve(std::ranges::distance(std::ranges::begin(r), std::ranges::end(r)));

	for (auto&& s : r)
	{
		std::string substr(std::ranges::begin(s), std::ranges::end(s));
		if (substr.find_first_not_of(delimiters) == std::string::npos)
			continue;
		output.emplace_back(std::move(substr));
	}

	return output;
}

std::size_t CILevenshteinDistance(std::string_view lArg, std::string_view rArg) noexcept
{
	std::vector<std::vector<std::size_t>> matrix(
		lArg.size() + 1,
		std::vector<std::size_t>(rArg.size() + 1, 0)
	);

	for (std::size_t row = 0; row <= lArg.size(); ++row)
		for (std::size_t column = 0; column <= rArg.size(); ++column)
		{
			if (row == 0)
				matrix[row][column] = column;
			else if (column == 0)
				matrix[row][column] = row;
			else
			{
				const char
					lChar = std::tolower(lArg[row - 1]),
					rChar = std::tolower(rArg[column - 1]);

				if (lChar == rChar)
					matrix[row][column] = matrix[row - 1][column - 1];
				else
					matrix[row][column] = std::min<std::size_t>({matrix[row - 1][column - 1],
						matrix[row - 1][column], matrix[row][column - 1]}) + 1;
			}
		}

	return matrix[lArg.size()][rArg.size()];
}