# LaunchDarkly Sample App for C++ and JavaScript

ToggleWear Mini is a one-page swag store that shows how to use LaunchDarkly
feature flags and targeting. The server is C++. The page is plain
JavaScript, with no framework and no build step.

It is meant for learning, so the code is short and uses the simplest form of
each SDK call.

![The ToggleWear Mini page, shopping as Alex Rivera. The bar at the top has the member message, the products have member prices, and the Under the hood section shows the context, the flags and the two logs.](docs/screenshot.jpg)

## What it shows

| Flag key            | Type    | Evaluated in         | What it does                                  |
| ------------------- | ------- | -------------------- | --------------------------------------------- |
| `announcementOffer` | String  | Browser (JavaScript) | Picks the message in the bar at the top       |
| `earlyAccessDrop`   | Boolean | Browser (JavaScript) | Shows or hides the "Early access" section     |
| `memberPricing`     | Boolean | Server (C++)         | Adds a 15% member discount to product prices  |

Use the **Shop as** menu to switch between five shoppers. Each shopper is a
LaunchDarkly context with a `role` and a `tier`. Segments group the shoppers
by those attributes, and the flags target the segments.

| Shopper        | Context key      | `role`      | `tier`     | Segment          |
| -------------- | ---------------- | ----------- | ---------- | ---------------- |
| Guest          | `guest`          | `shopper`   | `none`     | none             |
| Alex Rivera    | `alex-rivera`    | `shopper`   | `gold`     | Gold Members     |
| Diane Whitaker | `diane-whitaker` | `shopper`   | `platinum` | Platinum Members |
| Megan Caldwell | `megan-caldwell` | `beta`      | `none`     | Beta Testers     |
| Chris Donovan  | `chris-donovan`  | `developer` | `none`     | Developers       |

The page updates as soon as you change a flag in LaunchDarkly. There is no
need to reload.

The **Under the hood** section at the bottom of the page shows two more
things:

* **Reason**: why each flag has its value for the current shopper. For
  example, `RULE_MATCH (rule 1)` means the first targeting rule matched, and
  `FALLTHROUGH` means no rule matched, so the default rule was used.
* **Custom event log**: each **Add to cart** button sends a custom event
  named `add-to-cart` to LaunchDarkly. Metrics count custom events, so you
  can measure what a flag change does.

## Where to look in the code

| To learn how to...                 | Look at                                            |
| ---------------------------------- | -------------------------------------------------- |
| Connect the C++ SDK                | `main()` in `main.cc`                              |
| Build a context in C++             | `buildContext()` in `main.cc`                      |
| Evaluate a flag in C++             | `getProducts()` in `main.cc`                       |
| Get the reason for a flag value    | `getProducts()` in `main.cc`, and `showFlags()` in `static/js/app.js` |
| Send a custom event                | `addToCart()` in `main.cc`                         |
| Start the JavaScript SDK           | `start()` in `static/js/app.js`                    |
| Listen for flag changes            | `start()` in `static/js/app.js`                    |
| Evaluate a flag in JavaScript      | `showAnnouncement()` in `static/js/app.js`         |
| Switch to a different context      | `switchShopper()` in `static/js/app.js`            |

### A note on listeners

The JavaScript SDK has flag change listeners, and this app uses them
(`ldClient.on('change:flagKey', ...)`).

The C++ server SDK does not have a flag change listener. It does not need
one here: the C++ client keeps a streaming connection open, so every call to
`BoolVariation` uses the latest rules. To update the page when
`memberPricing` changes, the browser listens for that flag and asks the C++
server for the products again.

## Requirements

* A C++17 compiler
* CMake 3.19 or higher
* Boost 1.81 or higher
* OpenSSL
* Git, which CMake uses to download the libraries
* A LaunchDarkly account. A free trial or Developer plan is enough.
* A browser with internet access. The page loads the LaunchDarkly JavaScript
  SDK and a font from public CDNs.

To install the tools and libraries:

macOS, with [Homebrew](https://brew.sh):

```
xcode-select --install
brew install cmake boost openssl
```

Ubuntu 24.04 or higher:

```
sudo apt update
sudo apt install -y build-essential cmake git libboost-all-dev libssl-dev
```

Older Ubuntu and Debian releases come with a Boost that is too old.

Ubuntu 24.04 comes with Boost 1.83. The LaunchDarkly C++ SDK lists that one
version as not supported, but this app was built and run with it on Ubuntu
24.04 and works. If you do get a Boost error, use Ubuntu 25.10 or higher,
which comes with a newer Boost.

You do not need to download the LaunchDarkly C++ SDK or the web server
library ([cpp-httplib](https://github.com/yhirose/cpp-httplib)). CMake
downloads both when you build the app. The versions are set in
`CMakeLists.txt`.

To check your CMake version:

```
cmake --version
```

## LaunchDarkly setup

There are two ways to do this. Choose one.

### The quick way: run the setup script

The script creates the segments, the flags, their targeting rules and the
metric for you, and writes your keys to the `.env` file. It needs Python 3.
Ubuntu already has it, and on macOS it comes with the tools you installed
in **Requirements**.

1. In LaunchDarkly, open **Account settings**, then **Authorization**, and
   create an API access token with the **Writer** role. Copy the token.
2. Clone this repo and run the script from the project folder:

```
git clone https://github.com/launchdarkly-labs/ld-sample-app-cpp.git
cd ld-sample-app-cpp
python3 scripts/setup_launchdarkly.py
```

The script asks for the token. It creates a project named
**ToggleWear Mini** and uses its **Test** environment. To use a project you
already have, add `--project your-project-key`. The script then uses the
environment with the key `test`. If your project does not have one, also add
`--environment your-environment-key`.

It is safe to run the script again. It leaves alone anything that already
exists.

When it is done, skip to [Build](#build).

### The manual way

Do all of these steps in one project and one environment, for example the
**Test** environment of a new project. Segments and flag rules belong to an
environment, so use the keys from that same environment later.

#### 1. Create four segments

In **Segments**, choose **Create segment**, then **Rule-based segment**.
Give each segment one rule. Leave the context kind as `user`.

| Name             | Key                | Rule                               |
| ---------------- | ------------------ | ---------------------------------- |
| Developers       | `developers`       | `role` is one of `developer`       |
| Beta Testers     | `beta-testers`     | `role` is one of `beta`            |
| Gold Members     | `gold-members`     | `tier` is one of `gold`            |
| Platinum Members | `platinum-members` | `tier` is one of `platinum`        |

`role` and `tier` will not appear in the attribute menu until the app has
run once. Type the name and choose to add it.

#### 2. Create three flags

In **Flags**, choose **Create flag**. For every flag:

* Use the exact key shown. LaunchDarkly suggests a key based on the name, so
  edit the key before you save. Keys cannot be changed later.
* Check **SDKs using Client-side ID** under *Client-side SDK availability*.
  Without it, the browser cannot see the flag.

**Announcement Offer**

| Setting    | Value                                                     |
| ---------- | --------------------------------------------------------- |
| Key        | `announcementOffer`                                       |
| Type       | String                                                    |
| Variations | `free-shipping`, `first-order-discount`, `member-message` |

**Early Access Drop**

| Setting    | Value             |
| ---------- | ----------------- |
| Key        | `earlyAccessDrop` |
| Type       | Boolean           |
| Variations | `true`, `false`   |

**Member Pricing**

| Setting    | Value           |
| ---------- | --------------- |
| Key        | `memberPricing` |
| Type       | Boolean         |
| Variations | `true`, `false` |

#### 3. Add targeting rules

Open each flag, add the rule, set the default rule, turn the flag **On**,
then choose **Review and save**.

| Flag                | Rule                                                                           | Default rule            | When off                |
| ------------------- | ------------------------------------------------------------------------------ | ----------------------- | ----------------------- |
| `announcementOffer` | Context is in segment Gold Members or Platinum Members: serve `member-message` | serve `free-shipping`   | serve `free-shipping`   |
| `earlyAccessDrop`   | Context is in segment Beta Testers or Developers: serve `true`                 | serve `false`           | serve `false`           |
| `memberPricing`     | Context is in segment Gold Members or Platinum Members: serve `true`           | serve `false`           | serve `false`           |

The `first-order-discount` variation is not used by a rule. It is there for
you to try: make it the default rule and watch the bar change.

The app still runs if a flag is missing. It uses the fallback value in the
code instead.

#### 4. Create a metric

This step is optional. The app sends the `add-to-cart` event with or
without a metric. The metric is what counts the events in LaunchDarkly.

In **Metrics**, choose **Create metric**.

| Setting    | Value         |
| ---------- | ------------- |
| Name       | Add to cart   |
| Key        | `add-to-cart` |
| Event kind | Custom        |
| Event key  | `add-to-cart` |

#### 5. Copy your keys

Choose the project and environment you used above. Open the environment's
keys (press Cmd+K or Ctrl+K and search for "copy SDK key") and copy two
values:

* **SDK key**: starts with `sdk-`. This is a secret. The C++ server uses it.
* **Client-side ID**: a 24 character ID. This one is safe to send to
  browsers. The JavaScript SDK uses it.

## App setup

If you ran the setup script, this is already done. Skip to [Build](#build).

Clone this repo locally

```
git clone https://github.com/launchdarkly-labs/ld-sample-app-cpp.git
cd ld-sample-app-cpp
```

Add LaunchDarkly keys

Copy `.env.example` to `.env`:

```
cp .env.example .env
```

In the `.env` file, replace the fake keys with your SDK key and client-side ID:

```
LD_SDK_KEY=sdk-your-sdk-key
LD_CLIENT_KEY=your-client-side-id
```

The `.env` file is in `.gitignore`, so your keys will not be committed. You
can also set `LD_SDK_KEY` and `LD_CLIENT_KEY` as normal environment
variables instead of using a `.env` file.

## Build

From the project folder:

```
cmake -B build
cmake --build build --parallel 4
```

The first build downloads the libraries and compiles the LaunchDarkly SDK,
which takes a minute or two. Later builds are fast.

The `4` is how many files are compiled at the same time. A higher number is
faster but uses more memory.

## Run

To run the site, from the project folder:

```
cmake --build build --target run
```

This builds the app first if `main.cc` has changed, then starts it.

You can also start the app directly with `./build/ld-sample-app-cpp`. If you
do, run it from the project folder, not from inside `build`. The app looks
for the `.env` file and the `static` folder in the folder you run it from.

When it is ready you will see:

```
LaunchDarkly SDK successfully initialized!
ToggleWear Mini is running at http://localhost:3000
```

In your browser, navigate to:

```
http://localhost:3000
```

If you change `main.cc`, stop the server and run the same command again.
Changes to the files in `static` show up when you reload
the page.

Press Ctrl+C to stop the server. You may see a line such as
`make: *** [run] Interrupt`. That is normal.

## Try it

1. Choose **Megan Caldwell** in the **Shop as** menu. The Early access
   section appears, because she is in the Beta Testers segment.
2. Choose **Alex Rivera**. The announcement changes and prices show a member
   discount, because he is in the Gold Members segment.
3. In LaunchDarkly, change the default rule of `announcementOffer` to serve
   `first-order-discount` and save. Watch the bar change for the Guest
   shopper and a new line appear in the **Change listener log**.

4. Choose **Alex Rivera** again and look at the **Reason** column. It says
   `RULE_MATCH (rule 1)` for `memberPricing`, because the flag's first rule
   matched. In LaunchDarkly, turn `memberPricing` off and save. The reason
   changes to `OFF`. Turn the flag on again when you are done.
5. Choose **Add to cart** on any product. A new line appears in the
   **Custom event log**. The C++ server sent an `add-to-cart` event to
   LaunchDarkly for the current shopper.

The change listener log also gets new lines when you switch shoppers. The
listeners run whenever a flag value changes for the current context,
whatever the cause.

## Guarded rollout

A guarded rollout releases a change to a few people at a time, watches a
metric, and rolls the change back if the metric gets worse. You can see
one work with this sample: release the early access drop to everyone, and
let LaunchDarkly watch the `add-to-cart` metric.

One person who clicks through the store is not enough traffic for that.
The [`traffic`](traffic) folder has a generator that plays the part of
thousands of shoppers. It needs Python 3.10 or later.

```sh
python3 -m venv traffic/.venv
traffic/.venv/bin/pip install --requirement traffic/requirements.txt
traffic/.venv/bin/python traffic/generate.py
```

The generator reads the SDK key from the `.env` file of this sample.

Then start a guarded rollout on the default rule of the `earlyAccessDrop`
flag, with **Add to cart** as the metric to monitor. Run the generator
with `--mode regression` to see LaunchDarkly find the problem and roll the
flag back.

[traffic/README.md](traffic/README.md) has every step. Guarded rollouts
are available on select LaunchDarkly plans.

## Troubleshooting

| Problem                                      | Fix                                                                                                     |
| -------------------------------------------- | ------------------------------------------------------------------------------------------------------- |
| The setup script says `CERTIFICATE_VERIFY_FAILED` | Your Python cannot check web certificates. This happens with Python from python.org on macOS. Open the Python folder in **Applications** and run **Install Certificates.command**, or run the script with `/usr/bin/python3`. |
| CMake cannot find Boost or OpenSSL           | Install the libraries in **Requirements**, delete the `build` folder, and build again.          |
| `LD_SDK_KEY is not set`                      | A key is missing (the message may name `LD_CLIENT_KEY` instead). Create the `.env` file in the project folder and start the app with `cmake --build build --target run`. |
| `Could not find the static folder`           | Start the app with `cmake --build build --target run`, or run `./build/ld-sample-app-cpp` from the project folder. |
| `LaunchDarkly SDK failed to initialize`      | The SDK key is wrong. Copy it again. Make sure it is the SDK key, not the mobile key or client-side ID. |
| Browser console says `Environment not found` | The client-side ID is wrong, or it is from a different environment than the SDK key.                    |
| A flag never changes in the browser          | Check **SDKs using Client-side ID** on that flag, and check the flag key matches exactly.               |
| Switching shoppers changes nothing           | Check the flag is **On** and the segments are in the same environment as your keys.                     |
| `Could not start the server on port 3000`    | Another program is using the port. Stop the other program, or change `PORT` near the top of `main.cc` and build again. |

Enjoy!
