#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include "../src/presenter/WeightLossProjector.h"

using Catch::Approx;

TEST_CASE("WeightLossProjector - basic linear regression", "[WeightLossProjector]") {
    std::vector<double> weights = {200, 190, 192, 188, 187, 186, 186};
    WeightLossProjector testObject(weights);
    testObject.calculate();

    CHECK(testObject.getSlope() == Approx(-1.96).epsilon(0.01));
    CHECK(testObject.getIntercept() == Approx(197.714).epsilon(0.01));

    CHECK(testObject.weightAtDay(0) == Approx(197.71).epsilon(0.01));
    CHECK(testObject.weightAtDay(1) == Approx(195.75).epsilon(0.01));
    CHECK(testObject.weightAtDay(2) == Approx(193.78).epsilon(0.01));
    CHECK(testObject.weightAtDay(3) == Approx(191.82).epsilon(0.01));
    CHECK(testObject.weightAtDay(4) == Approx(189.85).epsilon(0.01));
    CHECK(testObject.weightAtDay(5) == Approx(187.88).epsilon(0.01));
    CHECK(testObject.weightAtDay(6) == Approx(186.85).epsilon(0.01));
}

TEST_CASE("WeightLossProjector - target goal calculation", "[WeightLossProjector]") {
    // Example: Weight is 223 and goal is 160
    std::vector<double> weights;
    double x = 223;
    while (x > 160) {
        weights.push_back(x);
        x = x - 0.2;
    }
    WeightLossProjector testObject(weights);
    testObject.calculate();

    long numberOfWeeks = testObject.numberOfWeeksToGoal(160);

    CHECK(45 == numberOfWeeks);
}

TEST_CASE("WeightLossProjector - steady weight loss", "[WeightLossProjector]") {
    SECTION("consistent daily loss") {
        std::vector<double> weights = {200, 199, 198, 197, 196, 195, 194};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Perfect linear relationship: slope should be -1
        CHECK(testObject.getSlope() == Approx(-1.0).epsilon(0.01));
        
        // Predict future weight
        CHECK(testObject.weightAtDay(10) == Approx(190).epsilon(0.5));
        CHECK(testObject.weightAtDay(20) == Approx(180).epsilon(0.5));
    }

    SECTION("rapid weight loss") {
        std::vector<double> weights = {250, 245, 240, 235, 230, 225, 220};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Losing 5 lbs per day (unrealistic but tests the math)
        CHECK(testObject.getSlope() == Approx(-5.0).epsilon(0.01));
        
        // Should reach 180 lbs goal quickly
        long weeksToGoal = testObject.numberOfWeeksToGoal(180);
        CHECK(weeksToGoal < 10); // Less than 10 weeks
    }

    SECTION("slow weight loss") {
        std::vector<double> weights = {200, 199.8, 199.6, 199.4, 199.2, 199.0, 198.8};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Losing 0.2 lbs per day
        CHECK(testObject.getSlope() == Approx(-0.2).epsilon(0.01));
        
        // Should take longer to reach goal
        long weeksToGoal = testObject.numberOfWeeksToGoal(180);
        CHECK(weeksToGoal > 10); // More than 10 weeks
    }
}

TEST_CASE("WeightLossProjector - fluctuating weights", "[WeightLossProjector]") {
    SECTION("daily fluctuations with downward trend") {
        std::vector<double> weights = {200, 201, 199, 200, 198, 199, 197};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Overall trend should be negative (losing weight)
        CHECK(testObject.getSlope() < 0);
        
        // Should still provide reasonable projections
        CHECK(testObject.weightAtDay(0) > 0);
        CHECK(testObject.weightAtDay(10) > 0);
    }

    SECTION("high variability") {
        std::vector<double> weights = {200, 195, 203, 198, 202, 196, 200};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // The regression should handle the noise
        double slope = testObject.getSlope();
        CHECK(slope != 0); // Should have some trend
    }
}

TEST_CASE("WeightLossProjector - edge cases", "[WeightLossProjector]") {
    SECTION("single data point") {
        std::vector<double> weights = {200};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // With one point, intercept should be close to that weight
        CHECK(testObject.getIntercept() == Approx(200).epsilon(0.1));
        
        // Weight at day 0 (which is x=1 in the implementation) should be predictable
        double predicted = testObject.weightAtDay(0);
        CHECK(predicted > 0);
    }

    SECTION("two data points") {
        std::vector<double> weights = {200, 198};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Should calculate a slope
        CHECK(testObject.getSlope() == Approx(-2.0).epsilon(0.01));
        
        // Should be able to project
        CHECK(testObject.weightAtDay(5) > 0);
    }

    SECTION("flat line - no weight change") {
        std::vector<double> weights = {200, 200, 200, 200, 200};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Slope should be zero or very close to it
        CHECK(testObject.getSlope() == Approx(0.0).epsilon(0.01));
        
        // All predictions should be around the same weight
        CHECK(testObject.weightAtDay(0) == Approx(200).epsilon(1.0));
        CHECK(testObject.weightAtDay(10) == Approx(200).epsilon(1.0));
    }

    SECTION("gaining weight") {
        std::vector<double> weights = {200, 201, 202, 203, 204, 205};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Slope should be positive
        CHECK(testObject.getSlope() > 0);
        
        // Future weight should be higher
        CHECK(testObject.weightAtDay(10) > 205);
    }
}

TEST_CASE("WeightLossProjector - goal date calculations", "[WeightLossProjector]") {
    SECTION("achievable goal") {
        std::vector<double> weights = {180, 179, 178, 177, 176, 175, 174};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        long weeksToGoal = testObject.numberOfWeeksToGoal(160);
        
        // Should be achievable in reasonable time
        CHECK(weeksToGoal > 0);
        CHECK(weeksToGoal < 100); // Less than 100 weeks
    }

    SECTION("already at goal") {
        std::vector<double> weights = {160, 159, 158, 157, 156};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        long weeksToGoal = testObject.numberOfWeeksToGoal(160);
        
        // Should be negative or very small (already there or past it)
        // The formula: ((goal - intercept) / slope) / 7
        // With negative slope and goal > current, this could be negative
        CHECK(weeksToGoal <= 0);
    }

    SECTION("goal far in future") {
        std::vector<double> weights = {250, 249.9, 249.8, 249.7, 249.6};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        long weeksToGoal = testObject.numberOfWeeksToGoal(150);
        
        // With slow weight loss, should take many weeks
        CHECK(weeksToGoal > 50);
    }
}

TEST_CASE("WeightLossProjector - realistic scenarios", "[WeightLossProjector]") {
    SECTION("typical dieting progress - 1-2 lbs per week") {
        std::vector<double> weights;
        // Start at 220, lose about 0.2 lbs per day (1.4 lbs per week)
        for (int i = 0; i < 30; i++) {
            weights.push_back(220 - (i * 0.2));
        }
        
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Check the rate of loss
        double slope = testObject.getSlope();
        CHECK(slope == Approx(-0.2).epsilon(0.01));
        
        // Check weeks to reach a healthy goal weight
        long weeksToGoal = testObject.numberOfWeeksToGoal(180);
        // (180 - intercept) / -0.2 / 7
        // Should be around 28-32 weeks given the rate
        CHECK(weeksToGoal > 20);
        CHECK(weeksToGoal < 40);
    }

    SECTION("plateau then continued loss") {
        std::vector<double> weights = {
            210, 209, 208, 207, 206,  // Week 1: good loss
            206, 206, 206, 205, 205,  // Week 2: plateau
            204, 203, 202, 201, 200   // Week 3: loss resumes
        };
        
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Overall trend should still be negative
        CHECK(testObject.getSlope() < 0);
        
        // Should handle the plateau in the regression
        double predicted30Days = testObject.weightAtDay(30);
        CHECK(predicted30Days < 200);
    }

    SECTION("weekly weigh-ins") {
        // More realistic: weigh once per week
        std::vector<double> weights = {
            215, 213, 211, 209, 207, 205, 203, 201
        };
        
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // About 2 lbs per data point
        CHECK(testObject.getSlope() == Approx(-2.0).epsilon(0.01));
        
        // Project to goal
        long weeksToGoal = testObject.numberOfWeeksToGoal(180);
        CHECK(weeksToGoal > 0);
    }
}

TEST_CASE("WeightLossProjector - mathematical properties", "[WeightLossProjector]") {
    SECTION("verify linear equation y = mx + b") {
        std::vector<double> weights = {200, 195, 190, 185, 180};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        double slope = testObject.getSlope();
        double intercept = testObject.getIntercept();

        // Verify that weightAtDay follows y = mx + b
        for (int day = 0; day < 10; day++) {
            double expected = (slope * day) + intercept;
            double actual = testObject.weightAtDay(day);
            CHECK(actual == Approx(expected).epsilon(0.001));
        }
    }

    SECTION("verify weeks calculation") {
        std::vector<double> weights = {200, 198, 196, 194, 192, 190};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        double slope = testObject.getSlope();
        double intercept = testObject.getIntercept();
        long goal = 160;

        // Manual calculation: numberOfWeeks = ((goal - intercept) / slope) / 7
        long expectedWeeks = ((goal - intercept) / slope) / 7;
        long actualWeeks = testObject.numberOfWeeksToGoal(goal);

        CHECK(actualWeeks == expectedWeeks);
    }

    SECTION("regression with perfect linear data") {
        // y = -2x + 200
        std::vector<double> weights;
        for (int i = 0; i < 10; i++) {
            weights.push_back(200 - (2.0 * i));
        }
        
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Should perfectly recover the slope and intercept
        CHECK(testObject.getSlope() == Approx(-2.0).epsilon(0.001));
        CHECK(testObject.getIntercept() == Approx(200.0).epsilon(0.001));
    }
}

TEST_CASE("WeightLossProjector - stress tests", "[WeightLossProjector]") {
    SECTION("large dataset") {
        std::vector<double> weights;
        // 365 days of data
        for (int i = 0; i < 365; i++) {
            weights.push_back(250 - (i * 0.15));
        }
        
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Should handle large dataset
        CHECK(testObject.getSlope() < 0);
        long weeksToGoal = testObject.numberOfWeeksToGoal(180);
        CHECK(weeksToGoal > 0);
    }

    SECTION("very small weight changes") {
        std::vector<double> weights = {
            150.00, 149.99, 149.98, 149.97, 149.96, 149.95
        };
        
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Should handle small decimal changes
        CHECK(testObject.getSlope() == Approx(-0.01).epsilon(0.001));
    }

    SECTION("high starting weight") {
        std::vector<double> weights = {450, 445, 440, 435, 430, 425};
        WeightLossProjector testObject(weights);
        testObject.calculate();

        // Should handle high weights
        CHECK(testObject.getSlope() == Approx(-5.0).epsilon(0.01));
        long weeksToGoal = testObject.numberOfWeeksToGoal(300);
        CHECK(weeksToGoal > 0);
    }
}
