#include <iostream>
#include <fstream>
#include <string>
#include <string_view>
#include <format>
#include <stdexcept>
#include <vector>
#include <map>
#include <chrono>
#include <filesystem>
#include <algorithm>
#include <cstddef>

enum class COMMAND{DISPLAY, PROPERTIES, CREATE, DELETE, RENAME, COPY, MOVE, SEARCH, FILTER};

void Display(const std::filesystem::path&, std::size_t) noexcept;
std::vector<std::filesystem::path> GetAllChildren(const std::filesystem::path&) noexcept;
void Strip(std::string&) noexcept;
std::vector<std::string> Split(std::string_view, char) noexcept;
std::size_t CILevenshteinDistance(std::string_view, std::string_view) noexcept;

int main()
{
	const std::map<std::string, COMMAND> commandToEnum{
		{"display", COMMAND::DISPLAY},
		{"properties", COMMAND::PROPERTIES},
		{"create", COMMAND::CREATE},
		{"delete", COMMAND::DELETE},
		{"rename", COMMAND::RENAME},
		{"copy", COMMAND::COPY},
		{"move", COMMAND::MOVE},
		{"search", COMMAND::SEARCH},
		{"filter", COMMAND::FILTER}
	};

	while (true)
	{
		try
		{
			std::string input;
			std::cout << "> ";
			std::getline(std::cin, input);
			Strip(input);
			if (input.empty())
				break;

			const std::size_t middleIndex = input.find(' ');
			if (middleIndex == std::string::npos)
				throw std::runtime_error{ "Command format: [command] [path(s)]" };

			const std::string commandStr{ input.substr(0, middleIndex) };
			const COMMAND command = commandToEnum.at(commandStr);
			const std::vector<std::string> components{ Split(input.substr(middleIndex + 1), '\"') };

			switch (command)
			{
			case COMMAND::DISPLAY:
			{
				if (components.size() != 1)
					throw std::runtime_error{ "Valid `display` format: display [directory]" };

				const std::filesystem::path directory{ components[0] };
				if (!std::filesystem::is_directory(directory))
					throw std::runtime_error{ std::format("\"{}\" is not a directory!",
															directory.string()) };

				Display(directory, 2);
				
				break;
			}
			case COMMAND::PROPERTIES:
			{
				if (components.size() != 1)
					throw std::runtime_error{ "Valid `properties` format: properties [directory]" };

				const std::filesystem::path directory{ components[0] };
				if (!std::filesystem::is_directory(directory))
					throw std::runtime_error{ std::format("\"{}\" is not a directory!",
															directory.string()) };

				const std::vector<std::filesystem::path> children{ GetAllChildren(directory) };
				for (const auto& path : children)
				{
					const auto lastEditedTime
						= std::chrono::floor<std::chrono::seconds>(
							std::chrono::time_point_cast<std::chrono::system_clock::duration>(
								std::filesystem::last_write_time(path)
								- std::filesystem::file_time_type::clock::now()
								+ std::chrono::system_clock::now()
						));

					std::string pathStr{ path.string() };
					pathStr = pathStr.substr(
									pathStr.find(directory.string()) + directory.string().size());

					if (std::filesystem::is_regular_file(path))
					{
						const double sizeInKb = std::filesystem::file_size(path) / 1'000.0;
						std::cout << std::format("\"..{}\" [{:.2f} KB, last edited {:%Y-%m-%d %H:%M:%S}]\n",
							pathStr, sizeInKb, lastEditedTime);
					}
					else
						std::cout << std::format("\"..{}\" [last edited {:%Y-%m-%d %H:%M:%S}]]\n",
							pathStr, lastEditedTime);
				}

				break;
			}
			case COMMAND::CREATE:
			{
				if (components.size() != 2)
					throw std::runtime_error{ "`create` format: create \"[path]\" \"[name]\"" };

				const std::string& name{ components[1] };
				const std::filesystem::path directory{ components[0] };
				if (!std::filesystem::is_directory(directory))
					throw std::runtime_error{ std::format("\"{}\" is not a directory!",
															directory.string()) };

				if (std::filesystem::path{ name }.has_extension())
					[[maybe_unused]] std::ofstream file{ std::format("{}\\{}",
																	directory.string(), name) };
				else
					std::filesystem::create_directory(std::format("{}\\{}",
																	directory.string(), name));

				break;
			}
			case COMMAND::DELETE:
			{
				if (components.size() != 1)
					throw std::runtime_error{ "`delete` format: delete \"[path]\"" };

				const std::filesystem::path path{ components[0] };

				if (std::filesystem::is_regular_file(path))
					std::filesystem::remove(path);
				else if (std::filesystem::is_directory(path))
					std::filesystem::remove_all(path);
				else
					throw std::runtime_error{
						std::format("\"{}\" is neither a directory nor a file", path.string())
					};

				break;
			}
			case COMMAND::RENAME:
			{
				if (components.size() != 2)
					throw std::runtime_error{"`rename` format: rename \"[path]\" \"[newName]\""};

				std::filesystem::path path{ components[0] };
				const std::string newName{ components[1] };

				if (!std::filesystem::is_directory(path) && !std::filesystem::is_regular_file(path))
					throw std::runtime_error{
						std::format("\"{}\" is neither a directory nor a file", path.string())
					};
				
				std::filesystem::path newPath = path;
				newPath.replace_filename(newName);
				std::filesystem::rename(path, newPath);

				break;
			}
			case COMMAND::COPY:
			{
				if (components.size() != 2)
					throw std::runtime_error{ "`copy` format: copy [sourcePath] [destinationPath]" };

				const std::filesystem::path
					sourcePath{ components[0] },
					destinationPath{ components[1] };

				if (std::filesystem::is_regular_file(sourcePath))
				{
					if (std::filesystem::is_directory(destinationPath))
					{
						std::string sourceContent(std::filesystem::file_size(sourcePath), '\0');
						std::ifstream sourceFile{ sourcePath.string() };
						sourceFile.read(sourceContent.data(), sourceContent.size());

						std::ofstream destinationFile{ std::format("{}\\{}",
							destinationPath.string(), sourcePath.filename().string()) };
						destinationFile << sourceContent;
					}
					else if (std::filesystem::is_regular_file(sourcePath))
						std::filesystem::copy_file(sourcePath, destinationPath);
					else
						throw std::runtime_error{
							std::format("\"{}\" is neither a directory nor a file",
										destinationPath.string())
						};
				}
				else if (std::filesystem::is_directory(sourcePath))
				{
					if (std::filesystem::is_directory(destinationPath))
						std::filesystem::copy(
							sourcePath,
							destinationPath,
							std::filesystem::copy_options::recursive
						);
					else
						throw std::runtime_error{
							std::format("\"{}\" is not a directory", destinationPath.string())
						};
				}
				else
					throw std::runtime_error{
						std::format("\"{}\" is neither a directory nor a file", sourcePath.string())
					};

				break;
			}
			case COMMAND::MOVE:
			{
				if (components.size() != 2)
					throw std::runtime_error{ "`move` format: move [sourcePath] [destinationPath]" };

				const std::filesystem::path
					sourcePath{ components[0] },
					destinationPath{ components[1] };

				if (std::filesystem::is_regular_file(sourcePath))
				{
					if (std::filesystem::is_directory(destinationPath))
					{
						std::string sourceContent(std::filesystem::file_size(sourcePath), '\0');
						std::ifstream sourceFile{ sourcePath.string() };
						sourceFile.read(sourceContent.data(), sourceContent.size());

						std::ofstream destinationFile{ std::format("{}\\{}",
							destinationPath.string(), sourcePath.filename().string()) };
						destinationFile << sourceContent;

						std::filesystem::remove(sourcePath);
					}
					else if (std::filesystem::is_regular_file(destinationPath))
						std::filesystem::copy(sourcePath, destinationPath);
					else
						throw std::runtime_error{
							std::format("\"{}\" is neither a file nor a directory",
								destinationPath.string())
						};

					std::filesystem::remove(sourcePath);
				}
				else if (std::filesystem::is_directory(sourcePath))
				{
					if (std::filesystem::is_directory(destinationPath))
						std::filesystem::copy(
							sourcePath,
							destinationPath,
							std::filesystem::copy_options::recursive
						);
					else
						throw std::runtime_error{ std::format("\"{}\" is not a directory",
																destinationPath.string()) };

					std::filesystem::remove_all(sourcePath);
				}
				else
					throw std::runtime_error{
						std::format("\"{}\" is neither a directory nor a file", sourcePath.string())
					};

				break;
			}
			case COMMAND::SEARCH:
			{
				if (components.size() != 2)
					throw std::runtime_error{
						"`search` format: search \"[directory]\" \"[term]\""
					};

				const std::string& searchTerm{ components[1] };
				const std::filesystem::path directory{ components[0] };
				if (!std::filesystem::is_directory(directory))
					throw std::runtime_error{ std::format("\"{}\" is not a directory!",
															directory.string()) };

				auto children = GetAllChildren(directory);
				std::sort(children.begin(), children.end(),
					[&](const std::filesystem::path& lArg, const std::filesystem::path& rArg) {
						const std::size_t lArgDistance = std::min<std::size_t>({
							CILevenshteinDistance(searchTerm, lArg.string()),
							CILevenshteinDistance(searchTerm, lArg.filename().string()),
							CILevenshteinDistance(searchTerm, lArg.stem().string())
						});

						const std::size_t rArgDistance = std::min<std::size_t>({
							CILevenshteinDistance(searchTerm, rArg.string()),
							CILevenshteinDistance(searchTerm, rArg.filename().string()),
							CILevenshteinDistance(searchTerm, rArg.stem().string())
						});

						return lArgDistance < rArgDistance;
					});

				const std::size_t count = std::min<std::size_t>(5, children.size());

				std::cout << "Did you mean...\n";
				for (std::size_t i = 0; i < count; ++i)
					std::cout << children[i] << '\n';

				break;
			}
			case COMMAND::FILTER:
			{
				if (components.size() != 2)
					throw std::runtime_error{
						"`filter` format: filter \"[directory]\" \"[extension]\""
					};

				const std::string& extension{ components[1] };
				const std::filesystem::path directory{ components[0] };
				if (!std::filesystem::is_directory(directory))
					throw std::runtime_error{ std::format("\"{}\" is not a directory!",
															directory.string()) };

				const auto children = GetAllChildren(directory);
				for (const auto& path : children)
					if (path.has_extension() && (path.extension().string() == extension))
						std::cout << path.string() << '\n';

				break;
			}
			}
		}
		catch (const std::exception& e)
		{
			std::cout << "Error> " << e.what();
		}

		std::cout << "\n\n";
	}

	return 0;
}