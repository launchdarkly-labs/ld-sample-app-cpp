#include "LDClient.h"

#include <httplib.h>
#include <inja/inja.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <boost/algorithm/string.hpp>

static const char *HOST = "0.0.0.0";
static const int PORT = 3000;

static bool loadEnvFile(const std::filesystem::path &file_path)
{
    if (!std::filesystem::exists(file_path)) {
        std::cout << "Error: The .env file does not exist." << std::endl;
        return false;
    }

    std::ifstream file(file_path);
    if (!file.is_open()) {
        std::cerr << "Error: Unable to open file " << file_path << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        boost::trim(line);
        if (line.empty() || line.find('#') == 0) {
            continue;
        }
        auto pos = line.find('=');
        if (pos != std::string::npos && pos > 0) {
            std::string key = line.substr(0, pos);
            std::string value = line.substr(pos + 1);
            if (setenv(key.c_str(), value.c_str(), 1) != 0) {
                std::cerr << "Error: Unable to set an environment variable from the .env file." << std::endl;
                return false;
            }
        }
    }
    return true;
}

static std::string getEnv(const char *name)
{
    const char *value = std::getenv(name);
    return value ? value : "";
}

static launchdarkly::Context buildContext()
{
    return launchdarkly::ContextBuilder()
        .Kind("user", "user-018e7bd4-ab96-782e-87b0-b1e32082b481")
        .Name("Miriam Wilson")
        .Set("language", "en")
        .Set("tier", "premium")
        .Set("userId", "mwilson")
        .Set("role", "developer")
        .Set("email", "miriam.wilson@example.com")
        .Kind("device", "device-018e7bd4-ab96-782e-87b0-b1e32082b481")
        .Set("os", "macOS")
        .Set("osVersion", "15.6")
        .Set("model", "MacBook Pro")
        .Set("manufacturer", "Apple")
        .Build();
}

int main(int argc, char *argv[])
{
    if (!loadEnvFile(".env")) {
        return 1;
    }

    // static/ and views/ are copied next to the executable by CMake
    std::filesystem::path baseDir = std::filesystem::path(argv[0]).parent_path();
    if (baseDir.empty()) {
        baseDir = ".";
    }
    const std::string clientKey = getEnv("LD_CLIENT_KEY");

    std::ofstream keysFile(baseDir / "static" / "js" / "keys.js");
    keysFile << "const clientKey = \"" << clientKey << "\";";
    keysFile.close();

    auto &client = LDClient::getInstance()->client;

    // Parse all templates up front so a broken or missing view fails at startup
    inja::Environment views((baseDir / "views").string() + "/");
    inja::Template indexView, aboutView, productsView, contactView;
    try {
        indexView = views.parse_template("index.html");
        aboutView = views.parse_template("about.html");
        productsView = views.parse_template("products.html");
        contactView = views.parse_template("contact.html");
    } catch (const std::exception &e) {
        std::cerr << "Error: Unable to load views: " << e.what() << std::endl;
        return 1;
    }

    auto renderPage = [&](const inja::Template &view, const std::string &title,
                          const httplib::Request &req, httplib::Response &res,
                          inja::json data = inja::json::object()) {
        data["title"] = title;
        data["clientKey"] = clientKey;
        data["currentPath"] = req.path;
        res.set_content(views.render(view, data), "text/html; charset=utf-8");
    };

    httplib::Server server;

    server.Get("/", [&](const httplib::Request &req, httplib::Response &res) {
        auto const context = buildContext();
        inja::json data;
        data["homePageSlider"] = client.BoolVariation(context, "release-home-page-slider", false);
        data["coffeePromo1"] = client.BoolVariation(context, "coffee-promo-1", false);
        data["coffeePromo2"] = client.BoolVariation(context, "coffee-promo-2", false);
        renderPage(indexView, "Home", req, res, data);
    });

    server.Get("/about", [&](const httplib::Request &req, httplib::Response &res) {
        renderPage(aboutView, "About", req, res);
    });

    server.Get("/products", [&](const httplib::Request &req, httplib::Response &res) {
        renderPage(productsView, "Products", req, res);
    });

    server.Get("/contact", [&](const httplib::Request &req, httplib::Response &res) {
        renderPage(contactView, "Contact", req, res);
    });

    server.Get("/api/banner", [&](const httplib::Request &, httplib::Response &res) {
        inja::json body;
        body["primaryBanner"] =
            client.StringVariation(buildContext(), "banner-text", "No banner text found!");
        res.set_content(body.dump(), "application/json");
    });

    if (!server.set_mount_point("/static", (baseDir / "static").string())) {
        std::cerr << "Error: The static directory does not exist." << std::endl;
        return 1;
    }

    std::cout << "*** Listening on http://localhost:" << PORT << std::endl;
    if (!server.listen(HOST, PORT)) {
        std::cerr << "Error: Unable to listen on port " << PORT << std::endl;
        return 1;
    }
    return 0;
}
