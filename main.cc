// ToggleWear Mini: a small storefront that shows how to use LaunchDarkly
// feature flags and targeting from C++ (this file) and from JavaScript
// in the browser (static/js/app.js).
//
// What to look for in this file:
//   1. Connecting to LaunchDarkly      -> main()
//   2. Building a context              -> buildContext()
//   3. Evaluating a flag for a context -> getProducts()
//   4. Sending a custom event          -> addToCart()

#include <launchdarkly/context_builder.hpp>
#include <launchdarkly/server_side/client.hpp>
#include <launchdarkly/server_side/config/config_builder.hpp>

#include <boost/json.hpp>
#include <httplib.h>

#include <chrono>
#include <cerrno>
#include <cmath>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <future>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

// The port the site runs on.
const int PORT = 3000;

// ---------------------------------------------------------------------------
// Sample data
// ---------------------------------------------------------------------------

// The people you can "shop as". Each one becomes a LaunchDarkly context.
// `role` and `tier` are the attributes the targeting rules look at.
struct Shopper {
    std::string key;
    std::string name;
    std::string role;  // "shopper", "beta" or "developer"
    std::string tier;  // "none", "gold" or "platinum"
    bool anonymous;
};

// clang-format off
const std::vector<Shopper> SHOPPERS = {
    {"guest",          "Guest",          "shopper",   "none",     true},
    {"alex-rivera",    "Alex Rivera",    "shopper",   "gold",     false},
    {"diane-whitaker", "Diane Whitaker", "shopper",   "platinum", false},
    {"megan-caldwell", "Megan Caldwell", "beta",      "none",     false},
    {"chris-donovan",  "Chris Donovan",  "developer", "none",     false},
};

struct Product {
    std::string name;
    int price;  // whole US dollars
    std::string image;
    bool earlyAccess;  // part of the "early access drop"
};

const std::vector<Product> PRODUCTS = {
    {"ToggleWear Hoodie",  68, "hoodie.webp",     true},
    {"ToggleWear Tee",     34, "tee.webp",        true},
    {"Bucket Hat",         34, "bucket-hat.webp", true},
    {"Checkerboard Socks", 18, "socks.webp",      true},
    {"ToggleWear Cap",     32, "cap.webp",        false},
    {"Enamel Mug Set",     28, "mugs.webp",       false},
    {"Sticker Pack",       12, "stickers.webp",   false},
    {"Canvas Tote",        24, "tote.webp",       false},
};
// clang-format on

// ---------------------------------------------------------------------------
// LaunchDarkly
// ---------------------------------------------------------------------------

// A context tells LaunchDarkly who a flag is being evaluated for.
// Targeting rules match on its attributes (here: role and tier).
// The browser builds the same context in static/js/app.js.
launchdarkly::Context buildContext(const Shopper& shopper) {
    return launchdarkly::ContextBuilder()
        .Kind("user", shopper.key)
        .Name(shopper.name)
        .Anonymous(shopper.anonymous)
        .Set("role", shopper.role)
        .Set("tier", shopper.tier)
        .Build();
}

// ---------------------------------------------------------------------------
// Routes
// ---------------------------------------------------------------------------

// GET /api/config
// Gives the browser what it needs to start the JavaScript SDK.
// The client-side ID is safe to share with browsers. The SDK key is not.
void getConfig(const std::string& clientSideId, httplib::Response& response) {
    boost::json::array shoppers;
    for (const Shopper& shopper : SHOPPERS) {
        shoppers.push_back({
            {"key", shopper.key},
            {"name", shopper.name},
            {"role", shopper.role},
            {"tier", shopper.tier},
            {"anonymous", shopper.anonymous},
        });
    }

    boost::json::object body = {
        {"clientSideId", clientSideId},
        {"shoppers", shoppers},
    };
    response.set_content(boost::json::serialize(body), "application/json");
}

// Finds the shopper the browser asked for. Falls back to the guest.
const Shopper& findShopper(const httplib::Request& request) {
    for (const Shopper& shopper : SHOPPERS) {
        if (shopper.key == request.get_param_value("shopper")) {
            return shopper;
        }
    }
    return SHOPPERS[0];
}

// Turns a reason into JSON for the browser, such as
// {"kind": "RULE_MATCH", "ruleIndex": 0} or
// {"kind": "ERROR", "errorKind": "FLAG_NOT_FOUND"}.
// The SDK gives the kind as an enum. Writing the enum to a stream gives
// its name in upper case, which is the form every LaunchDarkly SDK uses.
boost::json::value reasonToJson(const std::optional<launchdarkly::EvaluationReason>& reason) {
    if (!reason) {
        return nullptr;
    }
    std::ostringstream kind;
    kind << reason->Kind();
    boost::json::object json = {{"kind", kind.str()}};
    if (reason->RuleIndex()) {
        json["ruleIndex"] = *reason->RuleIndex();
    }
    if (reason->ErrorKind()) {
        std::ostringstream errorKind;
        errorKind << *reason->ErrorKind();
        json["errorKind"] = errorKind.str();
    }
    return json;
}

// GET /api/products?shopper=alex-rivera
// Evaluates the memberPricing flag in C++ for the chosen shopper.
void getProducts(launchdarkly::server_side::Client& client,
                 const httplib::Request& request,
                 httplib::Response& response) {
    launchdarkly::Context context = buildContext(findShopper(request));

    // Evaluate the flag. The last argument is the fallback value, used when
    // the flag does not exist or LaunchDarkly cannot be reached.
    //
    // BoolVariation() gives only the value. BoolVariationDetail() also
    // gives the reason for the value, such as which rule matched.
    launchdarkly::EvaluationDetail<bool> detail = client.BoolVariationDetail(context, "memberPricing", false);
    bool memberPricing = detail.Value();

    boost::json::array products;
    for (const Product& product : PRODUCTS) {
        // Members get 15% off, rounded to the nearest dollar.
        // memberPrice is null when there is no discount.
        boost::json::value memberPrice = nullptr;
        if (memberPricing) {
            memberPrice = std::lround(product.price * 0.85);
        }
        products.push_back({
            {"name", product.name},
            {"price", product.price},
            {"memberPrice", memberPrice},
            {"image", product.image},
            {"earlyAccess", product.earlyAccess},
        });
    }

    boost::json::object body = {
        {"memberPricing", memberPricing},
        {"memberPricingReason", reasonToJson(detail.Reason())},
        {"products", products},
    };
    response.set_content(boost::json::serialize(body), "application/json");
}

// POST /api/cart?shopper=alex-rivera&product=Bucket%20Hat
// Sends a custom event to LaunchDarkly. Metrics count these events, so
// you can measure what a flag change does to your shoppers.
void addToCart(launchdarkly::server_side::Client& client,
               const httplib::Request& request,
               httplib::Response& response) {
    launchdarkly::Context context = buildContext(findShopper(request));
    std::string product = request.get_param_value("product");

    // "add-to-cart" is the event key. A metric in LaunchDarkly listens for
    // this key. The data is optional and can be any JSON.
    client.Track(context, "add-to-cart", launchdarkly::Value::Object{{"product", product}});

    boost::json::object body = {
        {"event", "add-to-cart"},
        {"product", product},
    };
    response.set_content(boost::json::serialize(body), "application/json");
}

// ---------------------------------------------------------------------------
// Start up
// ---------------------------------------------------------------------------

// Reads the lines of a .env file, if there is one. Each line looks like
// NAME=value. Blank lines and lines that start with # are skipped.
std::map<std::string, std::string> readEnvFile() {
    std::map<std::string, std::string> values;
    std::ifstream file(".env");
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();  // the file has Windows line endings
        }
        size_t equals = line.find('=');
        if (line.empty() || line[0] == '#' || equals == std::string::npos) {
            continue;
        }
        values[line.substr(0, equals)] = line.substr(equals + 1);
    }
    return values;
}

// Reads a key from an environment variable, or from the .env file. The
// environment variable wins if both are set. If the key is missing, this
// prints a message and stops the app.
std::string readKey(const std::string& name) {
    static const std::map<std::string, std::string> envFile = readEnvFile();

    const char* variable = std::getenv(name.c_str());
    if (variable != nullptr) {
        return variable;
    }
    if (envFile.count(name) > 0) {
        return envFile.at(name);
    }
    std::cerr << name << " is not set. Add it to the .env file, or set it as an environment variable." << std::endl;
    std::exit(1);
}

// The web server. It is outside main() so that stopServer() can reach it.
httplib::Server server;

// This runs when you press Ctrl+C.
void stopServer(int) {
    server.stop();
}

int main() {
    std::string sdkKey = readKey("LD_SDK_KEY");
    std::string clientSideId = readKey("LD_CLIENT_KEY");

    // Connect to LaunchDarkly. Create one client and share it for the life
    // of the app. It keeps a streaming connection open, so flag changes
    // arrive within moments and every evaluation uses the latest rules.
    auto config = launchdarkly::server_side::ConfigBuilder(sdkKey).Build();
    if (!config) {
        std::cerr << "Could not create the LaunchDarkly client: " << config.error() << std::endl;
        return 1;
    }
    auto client = std::make_unique<launchdarkly::server_side::Client>(std::move(*config));

    // Wait up to 5 seconds for the first set of flag data.
    std::future<bool> started = client->StartAsync();
    if (started.wait_for(std::chrono::seconds(5)) == std::future_status::ready && started.get()) {
        std::cout << "LaunchDarkly SDK successfully initialized!" << std::endl;
    } else {
        std::cerr << "LaunchDarkly SDK failed to initialize. Flags will use fallback values." << std::endl;
    }

    // Note: unlike most LaunchDarkly server SDKs, the C++ server SDK does
    // not have a flag change listener yet. That is fine here: the client
    // always holds the latest flag data, so each request evaluates the
    // current rules. The browser listens for changes instead
    // (see static/js/app.js).

    server.Get("/api/config", [&](const httplib::Request&, httplib::Response& response) {
        getConfig(clientSideId, response);
    });
    server.Get("/api/products", [&](const httplib::Request& request, httplib::Response& response) {
        getProducts(*client, request, response);
    });
    server.Post("/api/cart", [&](const httplib::Request& request, httplib::Response& response) {
        addToCart(*client, request, response);
    });

    // Everything else is a plain file from the static folder. The header
    // tells browsers to check for a newer copy every time, so your edits
    // always show up.
    if (!server.set_mount_point("/", "static")) {
        std::cerr << "Could not find the static folder. Run the app from the project folder." << std::endl;
        return 1;
    }
    server.set_file_request_handler([](const httplib::Request&, httplib::Response& response) {
        response.set_header("Cache-Control", "no-cache");
    });

    // By default cpp-httplib lets two programs listen on the same port.
    // Turn that off, so that a busy port is reported as an error below.
    // SO_REUSEADDR lets you start the app again straight after stopping it
    // on macOS and Linux. Windows does not need it.
    server.set_socket_options([](socket_t socket) {
#ifndef _WIN32
        int yes = 1;
        setsockopt(socket, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
#endif
    });

    // Start listening. This fails if another program is using the port.
    if (!server.bind_to_port("0.0.0.0", PORT)) {
        std::cerr << "Could not start the server on port " << PORT << ": " << std::strerror(errno) << std::endl;
        return 1;
    }

    // Run the server until you press Ctrl+C.
    std::cout << "ToggleWear Mini is running at http://localhost:" << PORT << std::endl;
    std::signal(SIGINT, stopServer);
    server.listen_after_bind();

    // Send any analytics events that are still waiting, then disconnect.
    // The C++ SDK sends them in the background, so give it a moment.
    client->FlushAsync();
    std::this_thread::sleep_for(std::chrono::seconds(1));
    client.reset();
    std::cout << "Service closed successfully" << std::endl;
    return 0;
}
