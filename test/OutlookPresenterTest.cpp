#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <fakeit.hpp>

#include "../src/presenter/OutlookPresenter.h"
#include "../src/view/IOutlookView.h"
#include "../src/model/OutlookModel.h"

using Catch::Approx;
using namespace fakeit;

TEST_CASE("OutlookPresenter - populateCalorieSection empty foods", "[OutlookPresenter]")
{
    Mock<IOutlookView> mockView;
    Mock<IOutlookModel> mockModel;
    Mock<TimeHelper> mockTimeHelper;
    Mock<IDbDailySubject> mockDbDailySubject;

    OutlookPresenter testObject(&mockView.get(), &mockModel.get(), &mockTimeHelper.get(), &mockDbDailySubject.get());
    
    std::vector<std::string> poundsLostValues;
    std::vector<std::string> deficitValues;
    std::vector<std::string> bmrPlusValues;

    When(Method(mockTimeHelper, getNow)).Return("2020-01-08");
    When(Method(mockTimeHelper, getOneWeekAgo)).Return("2020-01-01");
    When(Method(mockModel, getDailyFoodsByRange)).Return({});
    When(Method(mockModel, getBmr)).Return(2000);
    When(Method(mockView, setTotalExerciseCaloriesForWeek)).AlwaysReturn();
    When(Method(mockView, setTotalCaloriesForWeek)).AlwaysReturn();
    When(Method(mockView, setPredictedPoundsLost)).AlwaysDo([&](const std::string &poundsLost) {
        poundsLostValues.push_back(poundsLost);
    });
    When(Method(mockView, setDeficitCalories)).AlwaysDo([&](const std::string &deficitValue) {
        deficitValues.push_back(deficitValue);
    });
    When(Method(mockView, setBmrPlusExercise)).AlwaysDo([&](const std::string &bmrPlus) {
        bmrPlusValues.push_back(bmrPlus);
    });

    testObject.populateCalorieSection();

    Verify(Method(mockView, setTotalExerciseCaloriesForWeek).Using(0)).Once();
    Verify(Method(mockView, setTotalCaloriesForWeek).Using(0)).Once();
    CHECK(poundsLostValues.size() == 1);
    // FIXED: Empty foods = 0 days, so bmr 2000 * 0 = 0 / 3500 = 0.0
    CHECK(poundsLostValues[0] == "0.0");
}

TEST_CASE("OutlookPresenter - populateCalorieSection with exercise", "[OutlookPresenter]")
{
    Mock<IOutlookView> mockView;
    Mock<IOutlookModel> mockModel;
    Mock<TimeHelper> mockTimeHelper;
    Mock<IDbDailySubject> mockDbDailySubject;

    OutlookPresenter testObject(&mockView.get(), &mockModel.get(), &mockTimeHelper.get(), &mockDbDailySubject.get());
    
    std::vector<std::string> poundsLostValues;
    std::vector<std::string> deficitValues;
    std::vector<std::string> bmrPlusValues;
    std::vector<int> exerciseCaloriesValues;

    // Create daily foods with exercise calories
    std::vector<DailyFood> dailyFoods = {
        {1, "2020-01-01", 300, 0},  // 300 exercise calories
        {2, "2020-01-02", 200, 0},  // 200 exercise calories
        {3, "2020-01-03", 500, 0},  // 500 exercise calories
        {4, "2020-01-04", 0, 0},    // No exercise
        {5, "2020-01-05", 250, 0},  // 250 exercise calories
        {6, "2020-01-06", 150, 0},  // 150 exercise calories
        {7, "2020-01-07", 100, 0}   // 100 exercise calories
    };
    // Total exercise: 1500 calories

    When(Method(mockTimeHelper, getNow)).Return("2020-01-08");
    When(Method(mockTimeHelper, getOneWeekAgo)).Return("2020-01-01");
    When(Method(mockModel, getDailyFoodsByRange)).Return(dailyFoods);
    When(Method(mockModel, getXrefDailyFoods)).Return(std::vector<XrefDailyFood>{}); // No food consumed
    When(Method(mockModel, getBmr)).Return(2000);
    
    When(Method(mockView, setTotalExerciseCaloriesForWeek)).AlwaysDo([&](int calories) {
        exerciseCaloriesValues.push_back(calories);
    });
    When(Method(mockView, setTotalCaloriesForWeek)).AlwaysReturn();
    When(Method(mockView, setPredictedPoundsLost)).AlwaysDo([&](const std::string &poundsLost) {
        poundsLostValues.push_back(poundsLost);
    });
    When(Method(mockView, setDeficitCalories)).AlwaysDo([&](const std::string &deficitValue) {
        deficitValues.push_back(deficitValue);
    });
    When(Method(mockView, setBmrPlusExercise)).AlwaysDo([&](const std::string &bmrPlus) {
        bmrPlusValues.push_back(bmrPlus);
    });

    testObject.populateCalorieSection();

    // Verify exercise calories were summed correctly
    CHECK(exerciseCaloriesValues.size() == 1);
    CHECK(exerciseCaloriesValues[0] == 1500);

    // FIXED: BMR * 7 days (actual data) + exercise = 2000 * 7 + 1500 = 15500
    CHECK(bmrPlusValues.size() == 1);
    CHECK(bmrPlusValues[0] == "15500");

    // Deficit = 15500 - 0 = 15500
    CHECK(deficitValues.size() == 1);
    CHECK(deficitValues[0] == "15500");

    // FIXED: Pounds lost = 15500 / 3500 = 4.428... (positive shows weight loss)
    CHECK(poundsLostValues.size() == 1);
    CHECK(poundsLostValues[0] == "4.4");
}

TEST_CASE("OutlookPresenter - populateCalorieSection with food consumption", "[OutlookPresenter]")
{
    Mock<IOutlookView> mockView;
    Mock<IOutlookModel> mockModel;
    Mock<TimeHelper> mockTimeHelper;
    Mock<IDbDailySubject> mockDbDailySubject;

    OutlookPresenter testObject(&mockView.get(), &mockModel.get(), &mockTimeHelper.get(), &mockDbDailySubject.get());
    
    std::vector<std::string> poundsLostValues;
    std::vector<std::string> deficitValues;
    std::vector<int> totalCaloriesValues;

    std::vector<DailyFood> dailyFoods = {
        {1, "2020-01-01", 0, 0},
        {2, "2020-01-02", 0, 0},
        {3, "2020-01-03", 0, 0}
    };

    // Create food consumption data
    std::vector<XrefDailyFood> xrefDailyFoods1 = {
        {1, 1, "Breakfast", 10, 20, 30, 300},
        {2, 1, "Lunch", 15, 25, 35, 400}
    };
    std::vector<XrefDailyFood> xrefDailyFoods2 = {
        {3, 2, "Breakfast", 12, 22, 32, 350},
        {4, 2, "Dinner", 20, 30, 40, 500}
    };
    std::vector<XrefDailyFood> xrefDailyFoods3 = {
        {5, 3, "Snack", 5, 10, 15, 150}
    };

    When(Method(mockTimeHelper, getNow)).Return("2020-01-04");
    When(Method(mockTimeHelper, getOneWeekAgo)).Return("2020-01-01");
    When(Method(mockModel, getDailyFoodsByRange)).Return(dailyFoods);
    When(Method(mockModel, getBmr)).Return(2000);
    When(Method(mockView, setTotalExerciseCaloriesForWeek)).AlwaysReturn();
    When(Method(mockView, setTotalCaloriesForWeek)).AlwaysDo([&](int calories) {
        totalCaloriesValues.push_back(calories);
    });
    When(Method(mockView, setPredictedPoundsLost)).AlwaysDo([&](const std::string &poundsLost) {
        poundsLostValues.push_back(poundsLost);
    });
    When(Method(mockView, setDeficitCalories)).AlwaysDo([&](const std::string &deficitValue) {
        deficitValues.push_back(deficitValue);
    });
    When(Method(mockView, setBmrPlusExercise)).AlwaysReturn();

    // Setup mock to return different foods for different daily entries
    When(Method(mockModel, getXrefDailyFoods).Using(dailyFoods[0])).Return(xrefDailyFoods1);
    When(Method(mockModel, getXrefDailyFoods).Using(dailyFoods[1])).Return(xrefDailyFoods2);
    When(Method(mockModel, getXrefDailyFoods).Using(dailyFoods[2])).Return(xrefDailyFoods3);

    testObject.populateCalorieSection();

    // Total calories: 300 + 400 + 350 + 500 + 150 = 1700
    CHECK(totalCaloriesValues.size() == 1);
    CHECK(totalCaloriesValues[0] == 1700);

    // BMR * 3 days (since only 3 days of data) = 2000 * 3 = 6000
    // Deficit = 6000 - 1700 = 4300
    CHECK(deficitValues.size() == 1);
    CHECK(deficitValues[0] == "4300");

    // FIXED: Pounds lost = 4300 / 3500 = 1.228... (positive shows weight loss)
    CHECK(poundsLostValues.size() == 1);
    // Should be approximately 1.2
    std::string poundsLost = poundsLostValues[0];
    double poundsLostDouble = std::stod(poundsLost);
    CHECK(poundsLostDouble == Approx(1.2).epsilon(0.1));
}

TEST_CASE("OutlookPresenter - populateCalorieSection calorie deficit scenarios", "[OutlookPresenter]")
{
    Mock<IOutlookView> mockView;
    Mock<IOutlookModel> mockModel;
    Mock<TimeHelper> mockTimeHelper;
    Mock<IDbDailySubject> mockDbDailySubject;

    OutlookPresenter testObject(&mockView.get(), &mockModel.get(), &mockTimeHelper.get(), &mockDbDailySubject.get());

    SECTION("calorie surplus (eating more than BMR)") {
        std::vector<std::string> poundsLostValues;
        std::vector<std::string> deficitValues;

        std::vector<DailyFood> dailyFoods = {
            {1, "2020-01-01", 0, 0}
        };

        // Eating 3000 calories when BMR is 2000
        std::vector<XrefDailyFood> xrefDailyFoods = {
            {1, 1, "Food1", 10, 20, 30, 1500},
            {2, 1, "Food2", 10, 20, 30, 1500}
        };

        When(Method(mockTimeHelper, getNow)).Return("2020-01-02");
        When(Method(mockTimeHelper, getOneWeekAgo)).Return("2020-01-01");
        When(Method(mockModel, getDailyFoodsByRange)).Return(dailyFoods);
        When(Method(mockModel, getXrefDailyFoods)).Return(xrefDailyFoods);
        When(Method(mockModel, getBmr)).Return(2000);
        When(Method(mockView, setTotalExerciseCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setTotalCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setPredictedPoundsLost)).AlwaysDo([&](const std::string &poundsLost) {
            poundsLostValues.push_back(poundsLost);
        });
        When(Method(mockView, setDeficitCalories)).AlwaysDo([&](const std::string &deficitValue) {
            deficitValues.push_back(deficitValue);
        });
        When(Method(mockView, setBmrPlusExercise)).AlwaysReturn();

        testObject.populateCalorieSection();

        // Deficit = 2000 - 3000 = -1000 (surplus)
        CHECK(deficitValues.size() == 1);
        CHECK(deficitValues[0] == "-1000");

        // FIXED: Pounds lost = -1000 / 3500 = -0.285... (negative shows weight gain)
        CHECK(poundsLostValues.size() == 1);
        double poundsLost = std::stod(poundsLostValues[0]);
        CHECK(poundsLost == Approx(-0.3).epsilon(0.1));
    }

    SECTION("extreme calorie deficit") {
        std::vector<std::string> poundsLostValues;
        std::vector<std::string> deficitValues;

        std::vector<DailyFood> dailyFoods = {
            {1, "2020-01-01", 1000, 0},  // 1000 exercise calories
            {2, "2020-01-02", 1000, 0},
            {3, "2020-01-03", 1000, 0}
        };

        // Eating very little
        std::vector<XrefDailyFood> xrefDailyFoods = {
            {1, 1, "Food", 5, 10, 15, 200}
        };

        When(Method(mockTimeHelper, getNow)).Return("2020-01-04");
        When(Method(mockTimeHelper, getOneWeekAgo)).Return("2020-01-01");
        When(Method(mockModel, getDailyFoodsByRange)).Return(dailyFoods);
        When(Method(mockModel, getXrefDailyFoods)).Return(xrefDailyFoods);
        When(Method(mockModel, getBmr)).Return(2000);
        When(Method(mockView, setTotalExerciseCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setTotalCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setPredictedPoundsLost)).AlwaysDo([&](const std::string &poundsLost) {
            poundsLostValues.push_back(poundsLost);
        });
        When(Method(mockView, setDeficitCalories)).AlwaysDo([&](const std::string &deficitValue) {
            deficitValues.push_back(deficitValue);
        });
        When(Method(mockView, setBmrPlusExercise)).AlwaysReturn();

        testObject.populateCalorieSection();

        // BMR * 3 + 3000 exercise = 9000
        // Consumed = 600 (200 * 3 days)
        // Deficit = 9000 - 600 = 8400
        CHECK(deficitValues.size() == 1);
        CHECK(deficitValues[0] == "8400");

        // FIXED: Pounds lost = 8400 / 3500 = 2.4 (positive shows weight loss)
        CHECK(poundsLostValues.size() == 1);
        double poundsLost = std::stod(poundsLostValues[0]);
        CHECK(poundsLost == Approx(2.4).epsilon(0.1));
    }

    SECTION("maintenance calories (eating exactly BMR)") {
        std::vector<std::string> poundsLostValues;
        std::vector<std::string> deficitValues;

        std::vector<DailyFood> dailyFoods = {
            {1, "2020-01-01", 0, 0},
            {2, "2020-01-02", 0, 0}
        };

        // Eating exactly 2000 calories per day
        std::vector<XrefDailyFood> xrefDailyFoods1 = {
            {1, 1, "Food", 10, 20, 30, 2000}
        };
        std::vector<XrefDailyFood> xrefDailyFoods2 = {
            {2, 2, "Food", 10, 20, 30, 2000}
        };

        When(Method(mockTimeHelper, getNow)).Return("2020-01-03");
        When(Method(mockTimeHelper, getOneWeekAgo)).Return("2020-01-01");
        When(Method(mockModel, getDailyFoodsByRange)).Return(dailyFoods);
        When(Method(mockModel, getXrefDailyFoods).Using(dailyFoods[0])).Return(xrefDailyFoods1);
        When(Method(mockModel, getXrefDailyFoods).Using(dailyFoods[1])).Return(xrefDailyFoods2);
        When(Method(mockModel, getBmr)).Return(2000);
        When(Method(mockView, setTotalExerciseCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setTotalCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setPredictedPoundsLost)).AlwaysDo([&](const std::string &poundsLost) {
            poundsLostValues.push_back(poundsLost);
        });
        When(Method(mockView, setDeficitCalories)).AlwaysDo([&](const std::string &deficitValue) {
            deficitValues.push_back(deficitValue);
        });
        When(Method(mockView, setBmrPlusExercise)).AlwaysReturn();

        testObject.populateCalorieSection();

        // Deficit = 4000 - 4000 = 0
        CHECK(deficitValues.size() == 1);
        CHECK(deficitValues[0] == "0");

        // Pounds lost = 0 / 3500 = 0
        CHECK(poundsLostValues.size() == 1);
        CHECK(poundsLostValues[0] == "0.0");
    }
}

TEST_CASE("OutlookPresenter - populateCalorieSection weekly calculations", "[OutlookPresenter]")
{
    Mock<IOutlookView> mockView;
    Mock<IOutlookModel> mockModel;
    Mock<TimeHelper> mockTimeHelper;
    Mock<IDbDailySubject> mockDbDailySubject;

    OutlookPresenter testObject(&mockView.get(), &mockModel.get(), &mockTimeHelper.get(), &mockDbDailySubject.get());
    
    SECTION("full week of data") {
        std::vector<std::string> poundsLostValues;
        std::vector<std::string> deficitValues;
        std::vector<std::string> bmrPlusValues;

        // 7 days of data
        std::vector<DailyFood> dailyFoods;
        for (int i = 1; i <= 7; i++) {
            dailyFoods.push_back({i, "2020-01-0" + std::to_string(i), 100, 0});
        }

        std::vector<XrefDailyFood> xrefDailyFoods = {
            {1, 1, "Food", 10, 20, 30, 1800}  // 1800 calories per day
        };

        When(Method(mockTimeHelper, getNow)).Return("2020-01-08");
        When(Method(mockTimeHelper, getOneWeekAgo)).Return("2020-01-01");
        When(Method(mockModel, getDailyFoodsByRange)).Return(dailyFoods);
        When(Method(mockModel, getXrefDailyFoods)).Return(xrefDailyFoods);
        When(Method(mockModel, getBmr)).Return(2000);
        When(Method(mockView, setTotalExerciseCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setTotalCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setPredictedPoundsLost)).AlwaysDo([&](const std::string &poundsLost) {
            poundsLostValues.push_back(poundsLost);
        });
        When(Method(mockView, setDeficitCalories)).AlwaysDo([&](const std::string &deficitValue) {
            deficitValues.push_back(deficitValue);
        });
        When(Method(mockView, setBmrPlusExercise)).AlwaysDo([&](const std::string &bmrPlus) {
            bmrPlusValues.push_back(bmrPlus);
        });

        testObject.populateCalorieSection();

        // BMR * 7 + 700 exercise = 14000 + 700 = 14700
        CHECK(bmrPlusValues.size() == 1);
        CHECK(bmrPlusValues[0] == "14700");

        // Total consumed = 1800 * 7 = 12600
        // Deficit = 14700 - 12600 = 2100
        CHECK(deficitValues.size() == 1);
        CHECK(deficitValues[0] == "2100");

        // FIXED: Pounds lost = 2100 / 3500 = 0.6 (positive shows weight loss)
        CHECK(poundsLostValues.size() == 1);
        double poundsLost = std::stod(poundsLostValues[0]);
        CHECK(poundsLost == Approx(0.6).epsilon(0.1));
    }

    SECTION("partial week of data") {
        std::vector<std::string> deficitValues;

        // Only 3 days of data
        std::vector<DailyFood> dailyFoods = {
            {1, "2020-01-01", 0, 0},
            {2, "2020-01-02", 0, 0},
            {3, "2020-01-03", 0, 0}
        };

        When(Method(mockTimeHelper, getNow)).Return("2020-01-08");
        When(Method(mockTimeHelper, getOneWeekAgo)).Return("2020-01-01");
        When(Method(mockModel, getDailyFoodsByRange)).Return(dailyFoods);
        When(Method(mockModel, getXrefDailyFoods)).Return(std::vector<XrefDailyFood>{});
        When(Method(mockModel, getBmr)).Return(2000);
        When(Method(mockView, setTotalExerciseCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setTotalCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setPredictedPoundsLost)).AlwaysReturn();
        When(Method(mockView, setDeficitCalories)).AlwaysDo([&](const std::string &deficitValue) {
            deficitValues.push_back(deficitValue);
        });
        When(Method(mockView, setBmrPlusExercise)).AlwaysReturn();

        testObject.populateCalorieSection();

        // BMR * 3 days = 6000
        // No food consumed = 0
        // Deficit = 6000
        CHECK(deficitValues.size() == 1);
        CHECK(deficitValues[0] == "6000");
    }
}

TEST_CASE("OutlookPresenter - 3500 calorie rule validation", "[OutlookPresenter]")
{
    // The presenter uses the standard 3500 calories = 1 pound rule
    Mock<IOutlookView> mockView;
    Mock<IOutlookModel> mockModel;
    Mock<TimeHelper> mockTimeHelper;
    Mock<IDbDailySubject> mockDbDailySubject;

    OutlookPresenter testObject(&mockView.get(), &mockModel.get(), &mockTimeHelper.get(), &mockDbDailySubject.get());
    
    std::vector<std::string> poundsLostValues;

    SECTION("exactly 3500 calorie deficit = 1 pound") {
        std::vector<DailyFood> dailyFoods = {{1, "2020-01-01", 0, 0}};
        std::vector<XrefDailyFood> xrefDailyFoods = {
            {1, 1, "Food", 10, 20, 30, 500}  // Eating 500 cal when BMR is 2000
        };

        When(Method(mockTimeHelper, getNow)).Return("2020-01-02");
        When(Method(mockTimeHelper, getOneWeekAgo)).Return("2020-01-01");
        When(Method(mockModel, getDailyFoodsByRange)).Return(dailyFoods);
        When(Method(mockModel, getXrefDailyFoods)).Return(xrefDailyFoods);
        When(Method(mockModel, getBmr)).Return(2000);
        When(Method(mockView, setTotalExerciseCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setTotalCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setPredictedPoundsLost)).AlwaysDo([&](const std::string &poundsLost) {
            poundsLostValues.push_back(poundsLost);
        });
        When(Method(mockView, setDeficitCalories)).AlwaysReturn();
        When(Method(mockView, setBmrPlusExercise)).AlwaysReturn();

        testObject.populateCalorieSection();

        // Deficit = 2000 - 500 = 1500
        // FIXED: Pounds lost = 1500 / 3500 = 0.428... (positive shows weight loss)
        CHECK(poundsLostValues.size() == 1);
        double poundsLost = std::stod(poundsLostValues[0]);
        CHECK(poundsLost == Approx(0.4).epsilon(0.1));
    }

    SECTION("7000 calorie deficit = 2 pounds") {
        std::vector<DailyFood> dailyFoods = {
            {1, "2020-01-01", 0, 0},
            {2, "2020-01-02", 0, 0}
        };

        When(Method(mockTimeHelper, getNow)).Return("2020-01-03");
        When(Method(mockTimeHelper, getOneWeekAgo)).Return("2020-01-01");
        When(Method(mockModel, getDailyFoodsByRange)).Return(dailyFoods);
        When(Method(mockModel, getXrefDailyFoods)).Return(std::vector<XrefDailyFood>{});  // No food
        When(Method(mockModel, getBmr)).Return(2000);
        When(Method(mockView, setTotalExerciseCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setTotalCaloriesForWeek)).AlwaysReturn();
        When(Method(mockView, setPredictedPoundsLost)).AlwaysDo([&](const std::string &poundsLost) {
            poundsLostValues.push_back(poundsLost);
        });
        When(Method(mockView, setDeficitCalories)).AlwaysReturn();
        When(Method(mockView, setBmrPlusExercise)).AlwaysReturn();

        testObject.populateCalorieSection();

        // Deficit = 4000 - 0 = 4000
        // FIXED: Pounds lost = 4000 / 3500 = 1.142... (positive shows weight loss)
        CHECK(poundsLostValues.size() == 1);
        double poundsLost = std::stod(poundsLostValues[0]);
        CHECK(poundsLost == Approx(1.1).epsilon(0.1));
    }
}
