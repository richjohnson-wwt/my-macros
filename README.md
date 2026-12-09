# C++ My Macros MVP (Model View Presenter)

This is an app that builds recipes and calculates the macros per serving. It was made as part of an exercise to evaluate the various code-assist AI tools on the gen-ai-research team.

Dependencies
------------

* [uv](https://docs.astral.sh/uv/) - manages the Python virtual environment (`.venv`) that provides Conan
* [Conan](https://conan.io/) 2.x - installed by `uv sync` (see `pyproject.toml`); fetches the C++ libraries (Catch2, FakeIt, spdlog, CLI11, SQLiteCpp, nlohmann_json) and a CMake build tool
* [wxWidgets](https://www.wxwidgets.org/) 3.x - installed locally, e.g. `brew install wxwidgets` (must be discoverable via `wx-config`)
* [SQLite](https://www.sqlite.org/index.html) - the `sqlite3` CLI is used to create the database (Mac comes with it)
* A C++17 compiler (Xcode Command Line Tools: `xcode-select --install`)

Build Notes
-------------

Run everything from the repository root unless noted. `uv sync` creates `.venv` with the Python version
in `.python-version` and installs Conan; there is no need to activate the venv, `uv run` uses it.

    uv sync
    uv run conan profile detect   # first time only, if you have no default Conan profile
    uv run conan install . --output-folder=build --build=missing
    cd build
    . ./conanbuild.sh
    cmake .. -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release
    cmake --build . -j"$(sysctl -n hw.ncpu)"
    . ./deactivate_conanbuild.sh
    cd ..

`. ./conanbuild.sh` puts the Conan-provided CMake on your `PATH`, so source it in every new shell before
re-running `cmake`. To use [ccache](https://ccache.dev/), `brew install ccache` and add
`-DCMAKE_CXX_COMPILER_LAUNCHER=ccache` to the configure step.

The build produces the app at `build/src/my-macros` and the test executables in `build/test/`.

DB
----

The app reads and writes `db/my-macro.sqlite3` (git-ignored). Create it once from the schema and seed data, from the repository root:

    sqlite3 db/my-macro.sqlite3 < db/my-macro.sql

Re-running that command drops and recreates the tables, which resets all data.
To use a different database file, set `MY_MACROS_DB=/path/to/file.sqlite3` before starting the app.

Running the App
----------

From the repository root, after building and creating the DB:

    ./build/src/my-macros

Stories
-----
Backlog

    * Goal - Create Goal top-level notebook

Completed

    * Explorer - Add popularity to Food list
    * Explorer - Food/Recipe Search (filter)
    * Recipe - Add Build Recipe
    * Food - Add Unit ComboBox
    * Food - FoodItem Add Food manually
    * Food - Update Food manually
    * Recipe - Update Recipe
    * Food - Delete
    * Recipe - Delete
    * Daily - Auto-create Today Date DailyFood in Db
    * Daily - Add Daily Food
    * Macro - 3rd panel macro breakdown
    * Food - StaticText for FoodItem. Use FoodItemEdit and FoodItemEditView panels
    * Recipe - StaticText for RecipeItem
    * Daily - Only create daily row if date is not in future

Running Tests
----------

The tests are Catch2 executables (one per `test/*.cpp` file) and need no database or UI. After building, from the build directory

    cd build
    ctest --output-on-failure

or run a single test executable directly

    ./test/MacroCalculatorTest
    ./test/OutlookPresenterTest
    ./test/WeightLossProjectorTest

Known issue: as of this writing the suite builds and runs but 13 of 23 test cases fail
(`OutlookPresenterTest` 0/6, `WeightLossProjectorTest` 3/9, `MacroCalculatorTest` 7/8 passing), because the
expected values in the tests do not match what the presenter code currently computes.
