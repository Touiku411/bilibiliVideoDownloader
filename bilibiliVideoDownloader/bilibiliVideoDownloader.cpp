#define _SILENCE_CXX20_U8PATH_DEPRECATION_WARNING
#include <iostream>
#include <string>
#include <fstream>
#include <regex>
#include <cstdlib>
#include <filesystem>
#include <ctime>
namespace fs = std::filesystem;
using namespace std;

const string OUTPUT_DIR_NAME = "[Merged_Videos]";

string path_to_utf8_str(const fs::path& p) {
    auto u8 = p.u8string();
    return string(u8.begin(), u8.end());
}
string clean_filename(string title) {
    regex illegal_chars(R"([\\/*?:"<>|])");
    string cleaned = regex_replace(title, illegal_chars, "");
    //過濾換行
    regex control_chars(R"([\x00-\x1f])");
    cleaned = regex_replace(cleaned, control_chars, "");
    return cleaned;
}

string get_title_from_json(const fs::path& json_path) {
    ifstream file(json_path);
    if (!file.is_open()) return "unknown";

    string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    regex title_regex(R"fix("title"\s*:\s*"([^"]*)")fix");
    regex part_regex(R"fix("part"\s*:\s*"([^"]*)")fix");

    smatch match;
    string title = "unknown";
    string part = "";

    if (regex_search(content, match, title_regex)) {
        title = match[1].str();
    }
    if (regex_search(content, match, part_regex)) {
        part = match[1].str();
    }
    string fullname = title;
    if (!part.empty() && part != title) {
        fullname = title + "-" + part;
    }
    return clean_filename(fullname);
}

int main()
{
    srand(time(0));
    system("chcp 65001 > nul");
    cout << "Please enter the Bilibili download directory path:";
    string input_path;
    getline(cin, input_path);
    while (!input_path.empty() && (input_path.front() == '"' || input_path.front() == ' '))
        input_path.erase(0, 1);
    while (!input_path.empty() && (input_path.back() == '"' || input_path.back() == ' '))
        input_path.pop_back();
    fs::path base_dir = fs::u8path(input_path);

    if (!fs::exists(base_dir)) {
        cout << "Error: Path does not exist!" << endl;
        cout << "Read path: [" << path_to_utf8_str(base_dir) << "]" << endl;
        system("pause");
        return 1;
    }

    fs::path output_dir = base_dir / OUTPUT_DIR_NAME;
    if (!fs::exists(output_dir)) {
        fs::create_directories(output_dir);
    }
    cout << "Scanning: " << path_to_utf8_str(base_dir) << " ..." << endl;
    cout << "------------------------------------------" << endl;

    int success_count = 0;
    for (const auto& entry : fs::recursive_directory_iterator(base_dir)) {
        if (entry.is_directory())continue;
        if (entry.path().filename() == "video.m4s") {
            fs::path video_path = entry.path();
            fs::path audio_path = video_path.parent_path() / "audio.m4s";
            if (fs::exists(audio_path)) {
                fs::path parent_dir = video_path.parent_path().parent_path();//c_xxx
                fs::path json_path = parent_dir / "entry.json";

                string filename = "unknown";
                if (fs::exists(json_path)) {
                    filename = get_title_from_json(json_path);
                }
                else {
                    filename = clean_filename(path_to_utf8_str(parent_dir.filename()));
                }
                if (filename.empty()) {
                    filename = "video_" + to_string(rand());
                }
                fs::path output_file;
                try {
                    output_file = output_dir / fs::u8path(filename + ".mp4");
                }
                catch (...) {
                    filename = "video_" + to_string(rand());
                    output_file = output_dir / (filename + ".mp4");
                    cout << "[Warning] Path creation failed. Renamed to: " << filename << endl;
                }
                if (fs::exists(output_file)) {
                    cout << "[skip] " << filename << " already exists\n";
                    continue;
                }
                cout << "[processing] ...";

                wstring cmd = L"ffmpeg -loglevel error -i \"" + video_path.wstring() + L"\" " +
                    L"-i \"" + audio_path.wstring() + L"\" " +
                    L"-c copy -y \"" + output_file.wstring() + L"\"";
                /*wcout << L"\nCMD: " << cmd << endl;*/

                int result = _wsystem(cmd.c_str());
                if (result == 0) {
                    cout << filename << "  ->  success!\n";
                    success_count++;
                }
                else {
                    cout << " -> Failed (Code: " << result << ")" << endl;
                    cout << "    Make sure 'ffmpeg' is installed and in your PATH." << endl;
                }
            }
        }
    }
    cout << "------------------------------------------" << endl;
    cout << "All done! Total processed: " << success_count << endl;
    system("pause");
    return 0;
}
