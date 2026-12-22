#include <algorithm>
#include <cctype>
#include <map>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <macros.hpp>
#include <nlohmann/json.hpp>
#include <regex>
#include <string>


namespace fs = std::filesystem;
using json = nlohmann::ordered_json;


#define MERGE_JSON "geodeify.json"
#define OUTPUT_JSON "mod.json"


std::string replaceUnderscores(std::string value) {
    for (char& character : value) {
        if (character == '_') {
            character = ' ';
        }
    }

    return value;
}


int main() {
    try {
        std::cout << "Creating mod.json for geode!\n";

        json tagSettings = json::object();


        if (!fs::exists(SOURCE_DIRECTORY)) {
            std::cerr
                << "Error: Mod's code folder doesn't exist? "
                << SOURCE_DIRECTORY
                << '\n';

            return 1;
        }


        for (const auto& entry :
             fs::recursive_directory_iterator(SOURCE_DIRECTORY)) {

            if (!entry.is_regular_file()) {
                continue;
            }

            if (entry.path().extension() != ".cpp") {
                continue;
            }


            std::ifstream file(entry.path());

            if (!file) {
                std::cerr
                    << "Warning: failed to open "
                    << entry.path().string()
                    << '\n';

                continue;
            }


            std::string line;

            while (std::getline(file, line)) {
                std::smatch match;


                bool found = std::regex_search(
                    line,
                    match,
                    commentPattern
                );


                if (!found) {
                    found = std::regex_search(
                        line,
                        match,
                        macroPattern
                    );
                }


                if (!found) {
                    continue;
                }

                const std::string name = match[1].str();
                std::string TrueName = "";

                std::string afterLast;


                if (
                    match.size() > 2 &&
                    match[2].matched &&
                    !match[2].str().empty()
                ) {
                    TrueName = match[2].str();
                }

                {
                    const std::size_t separator = name.rfind('/');

                    if (separator == std::string::npos) {
                        afterLast = name;
                    }
                    else {
                        afterLast = name.substr(separator + 1);
                    }
                    if (TrueName.empty()) {
                        TrueName = afterLast;
                    };
                }


                if (tagSettings.contains(name)) {
                    continue;
                }


                tagSettings[name] = {
                    {
                        "name",
                        replaceUnderscores(TrueName)
                    },
                    {
                        "description",
                        afterLast
                    },
                    {
                        "type",
                        "bool"
                    },
                    {
                        "default",
                        false
                    }
                };


                std::cout
                    << "Found tag: "
                    << name
                    << " with name "
                    << TrueName
                    << "description" << afterLast
                    << '\n';
            }
        }


        json modData = json::object();


        if (fs::exists(MERGE_JSON)) {
            std::ifstream input(MERGE_JSON);

            if (!input) {
                std::cerr
                    << "Error: failed to open "
                    << MERGE_JSON
                    << '\n';

                return 1;
            }


            try {
                input >> modData;
            }
            catch (const json::parse_error& error) {
                std::cerr
                    << "Error: failed to parse "
                    << MERGE_JSON
                    << ":\n"
                    << error.what()
                    << '\n';

                return 1;
            }
        }


        json existingSettings = json::object();


        if (
            modData.contains("settings") &&
            modData["settings"].is_object()
        ) {
            existingSettings = modData["settings"];
        }


        // A title per integration lets Geode collapse and search related switches.
        std::map<std::string, json> groups;
        for (auto& [key, value] : tagSettings.items()) {
            if (existingSettings.contains(key)) continue;
            auto id = key.substr(0, key.find('/'));
            auto label = value["name"].get<std::string>();
            if (label.ends_with("Layer")) label.resize(label.size() - 5);
            label = std::regex_replace(label, std::regex("([A-Z])([A-Z][a-z])"), "$1 $2");
            label = std::regex_replace(label, std::regex("([a-z])([A-Z0-9])"), "$1 $2");
            value["name"] = label;
            groups[id][key] = value;
        }

        json mergedSettings = existingSettings;
        for (auto& [id, settings] : groups) {
            auto title = replaceUnderscores(id.substr(id.find('.') + 1));
            std::replace(title.begin(), title.end(), '-', ' ');
            for (size_t i = 0; i < title.size(); ++i) {
                if (!i || title[i - 1] == ' ')
                    title[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(title[i])));
            }
            if (id == "geode.loader") title = "Geode";
            mergedSettings["mod-title-" + id] = {{"type", "title"}, {"name", title}};
            for (auto& [key, value] : settings.items()) mergedSettings[key] = value;
        }

        for (auto& [key, value] : mergedSettings.items()) {
            if (!tagSettings.contains(key)) continue;
            auto owner = key.substr(0, key.find('/'));
            std::string description = "Replace the background on this screen.";
            if (owner != "gd") description += " Requires " + owner + ".";
            for (auto folder : {"", "sapphire/"}) {
                auto path = std::string("previews/") + folder + key + "Preview.png";
                if (fs::exists(path)) {
                    description += std::string("\n\n[") + (*folder ? "Sapphire" : "Default") +
                        " preview](https://raw.githubusercontent.com/Fookwire/Geode-Menus/master/" + path + ")";
                }
            }
            value["description"] = description;
        }

        json outputData = json::object();


        for (auto& [key, value] : modData.items()) {

            if (key == "settings") {
                outputData[key] = std::move(mergedSettings);
            }
            else {
                outputData[key] = value;
            }
        }


        if (!modData.contains("settings")) {
            outputData["settings"] = std::move(mergedSettings);
        }


        std::ofstream output(OUTPUT_JSON);


        if (!output) {
            std::cerr
                << "Error: failed to create "
                << OUTPUT_JSON
                << '\n';

            return 1;
        }


        output << outputData.dump(4) << '\n';


        std::cout
            << "Processed "
            << tagSettings.size()
            << " tags and generated "
            << OUTPUT_JSON
            << '\n';


        return 0;
    }


    catch (const fs::filesystem_error& error) {
        std::cerr
            << "Filesystem error: "
            << error.what()
            << '\n';

        return 1;
    }


    catch (const json::exception& error) {
        std::cerr
            << "JSON error: "
            << error.what()
            << '\n';

        return 1;
    }


    catch (const std::exception& error) {
        std::cerr
            << "Error: "
            << error.what()
            << '\n';

        return 1;
    }
}
