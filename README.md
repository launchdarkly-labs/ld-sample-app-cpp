# LaunchDarkly Sample App for C++

## Requirements

* C++ 17+ compiler and dev tools
  - cmake 3.19+
  - boost 1.81+
  - openssl 1.1+
  - libpthread

The web server ([cpp-httplib](https://github.com/yhirose/cpp-httplib)) and template engine ([inja](https://github.com/pantor/inja)) are header-only and are downloaded automatically by cmake.

* LaunchDarkly Flags:
  - **Release: UI Enhancements**, key: `release-ui-enhancements`
  - **Release: Home Page Slider**, key: `release-home-page-slider`
  - **Coffee Promo 1**, key: `coffee-promo-1`
  - **Coffee Promo 2**, key: `coffee-promo-2`
  - **Banner Text**, key: `banner-text`

## Setup

NOTE: These specific instructions are for Ubuntu 24 LTS.

Install libraries and dev tools

```
apt update
apt install -y build-essential cmake openssl libc6-dev libpthread-stubs0-dev git libboost-all-dev zlib1g-dev libssl-dev
```

Clone this repo and the SDK repo and build the app (the SDK is built as part of the app)

```
git clone https://github.com/launchdarkly-labs/ld-sample-app-cpp
cd ld-sample-app-cpp
git clone https://github.com/launchdarkly/cpp-sdks.git
mkdir build && cd build
cmake ..
cmake --build .
```

Add LaunchDarkly keys

* While still in the `build` directory, rename `.env.example` to `.env`
* In the `.env` file, replace the fake keys with your LaunchDarkly SDK key and client-side key

## Run

To run the site, from the `build` directory:

```
./ld-sample-app-cpp
```

In your browser, navigate to:

```
http://localhost:3000
```

Enjoy!
