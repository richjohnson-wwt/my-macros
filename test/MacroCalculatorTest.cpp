#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include "../src/presenter/MacroCalculator.h"
#include "../src/model/MyMacroTypes.h"

using Catch::Approx;

TEST_CASE("MacroCalculator - calculateFatPercent", "[MacroCalculator]") {
    MacroCalculator calculator;

    SECTION("calculates fat percentage correctly") {
        // 20g fat * 9 cal/g = 180 calories from fat
        // 180 / 2000 total = 9% from fat
        double result = calculator.calculateFatPercent(20.0, 2000);
        CHECK(result == Approx(9.0).epsilon(0.01));
    }

    SECTION("handles zero fat") {
        double result = calculator.calculateFatPercent(0.0, 2000);
        CHECK(result == 0.0);
    }

    SECTION("handles high fat percentage") {
        // 100g fat * 9 = 900 calories from fat
        // 900 / 1000 = 90%
        double result = calculator.calculateFatPercent(100.0, 1000);
        CHECK(result == Approx(90.0).epsilon(0.01));
    }

    SECTION("handles fractional grams") {
        // 15.5g fat * 9 = 139.5 calories
        // 139.5 / 1500 = 9.3%
        double result = calculator.calculateFatPercent(15.5, 1500);
        CHECK(result == Approx(9.3).epsilon(0.01));
    }
}

TEST_CASE("MacroCalculator - calculateProteinPercent", "[MacroCalculator]") {
    MacroCalculator calculator;

    SECTION("calculates protein percentage correctly") {
        // 50g protein * 4 cal/g = 200 calories (FIXED: now uses correct 4 cal/g)
        // 200 / 2000 = 10%
        double result = calculator.calculateProteinPercent(50.0, 2000);
        CHECK(result == Approx(10.0).epsilon(0.01));
    }

    SECTION("handles zero protein") {
        double result = calculator.calculateProteinPercent(0.0, 2000);
        CHECK(result == 0.0);
    }

    SECTION("handles fractional grams") {
        // 25.5g protein * 4 = 102 calories
        // 102 / 1500 = 6.8%
        double result = calculator.calculateProteinPercent(25.5, 1500);
        CHECK(result == Approx(6.8).epsilon(0.01));
    }
}

TEST_CASE("MacroCalculator - calculateCarbPercent", "[MacroCalculator]") {
    MacroCalculator calculator;

    SECTION("calculates carb percentage correctly") {
        // 100g carbs * 4 cal/g = 400 calories (FIXED: now uses correct 4 cal/g)
        // 400 / 2000 = 20%
        double result = calculator.calculateCarbPercent(100.0, 2000);
        CHECK(result == Approx(20.0).epsilon(0.01));
    }

    SECTION("handles zero carbs") {
        double result = calculator.calculateCarbPercent(0.0, 2000);
        CHECK(result == 0.0);
    }
}

TEST_CASE("MacroCalculator - calculateFoodMacros", "[MacroCalculator]") {
    MacroCalculator calculator;

    SECTION("calculates food macros with multiplier 1.0") {
        Food food{
            .id = 1,
            .name = "Chicken Breast",
            .fat = 3,
            .protein = 31,
            .carb = 0,
            .calories = 165,
            .quantity = 100.0,
            .unit_id = 1,
            .popularity = 10
        };

        CalculatedMacros result = calculator.calculateFoodMacros(food, 1.0);

        // Fat: 3g * 9 = 27 cal
        // Protein: 31g * 4 = 124 cal
        // Carb: 0g * 4 = 0 cal
        // Total: 151 cal
        CHECK(result.fatGrams == Approx(3.0).epsilon(0.01));
        CHECK(result.proteinGrams == Approx(31.0).epsilon(0.01));
        CHECK(result.carbGrams == Approx(0.0).epsilon(0.01));
        CHECK(result.calories == Approx(151).epsilon(0.01));
    }

    SECTION("calculates food macros with multiplier 2.0") {
        Food food{
            .id = 1,
            .name = "Rice",
            .fat = 1,
            .protein = 4,
            .carb = 45,
            .calories = 206,
            .quantity = 100.0,
            .unit_id = 1,
            .popularity = 5
        };

        CalculatedMacros result = calculator.calculateFoodMacros(food, 2.0);

        // Fat: 1g * 2 * 9 = 18 cal
        // Protein: 4g * 2 * 4 = 32 cal
        // Carb: 45g * 2 * 4 = 360 cal
        // Total: 410 cal
        CHECK(result.fatGrams == Approx(2.0).epsilon(0.01));
        CHECK(result.proteinGrams == Approx(8.0).epsilon(0.01));
        CHECK(result.carbGrams == Approx(90.0).epsilon(0.01));
        CHECK(result.calories == Approx(410).epsilon(0.01));
    }

    SECTION("calculates food macros with fractional multiplier") {
        Food food{
            .id = 1,
            .name = "Butter",
            .fat = 81,
            .protein = 1,
            .carb = 1,
            .calories = 717,
            .quantity = 100.0,
            .unit_id = 1,
            .popularity = 3
        };

        CalculatedMacros result = calculator.calculateFoodMacros(food, 0.5);

        // Fat: 81g * 0.5 * 9 = 364.5 cal
        // Protein: 1g * 0.5 * 4 = 2 cal
        // Carb: 1g * 0.5 * 4 = 2 cal
        // Total: 368.5 cal
        CHECK(result.fatGrams == Approx(40.5).epsilon(0.01));
        CHECK(result.proteinGrams == Approx(0.5).epsilon(0.01));
        CHECK(result.carbGrams == Approx(0.5).epsilon(0.01));
        CHECK(result.calories == Approx(368.5).epsilon(0.01));
    }

    SECTION("handles zero macros") {
        Food food{
            .id = 1,
            .name = "Water",
            .fat = 0,
            .protein = 0,
            .carb = 0,
            .calories = 0,
            .quantity = 100.0,
            .unit_id = 1,
            .popularity = 1
        };

        CalculatedMacros result = calculator.calculateFoodMacros(food, 1.0);

        CHECK(result.fatGrams == 0.0);
        CHECK(result.proteinGrams == 0.0);
        CHECK(result.carbGrams == 0.0);
        CHECK(result.calories == 0);
    }
}

TEST_CASE("MacroCalculator - calculateTotalFatGrams", "[MacroCalculator]") {
    MacroCalculator calculator;

    SECTION("calculates total fat from multiple ingredients") {
        Food food1{.id = 1, .name = "Chicken", .fat = 3, .protein = 31, .carb = 0, 
                   .calories = 165, .quantity = 100.0, .unit_id = 1, .popularity = 10};
        Food food2{.id = 2, .name = "Oil", .fat = 100, .protein = 0, .carb = 0, 
                   .calories = 884, .quantity = 100.0, .unit_id = 1, .popularity = 5};
        
        Unit unit1{.id = 1, .name = "gram"};

        std::vector<Ingredient> ingredients = {
            {.food = food1, .unitMultiplier = 2.0, .unit = unit1},
            {.food = food2, .unitMultiplier = 0.5, .unit = unit1}
        };

        double result = calculator.calculateTotalFatGrams(ingredients);
        
        // Chicken: 3g * 2.0 = 6g
        // Oil: 100g * 0.5 = 50g
        // Total: 56g
        CHECK(result == Approx(56.0).epsilon(0.01));
    }

    SECTION("handles empty ingredients list") {
        std::vector<Ingredient> ingredients;
        double result = calculator.calculateTotalFatGrams(ingredients);
        CHECK(result == 0.0);
    }

    SECTION("handles single ingredient") {
        Food food{.id = 1, .name = "Butter", .fat = 81, .protein = 1, .carb = 1, 
                  .calories = 717, .quantity = 100.0, .unit_id = 1, .popularity = 3};
        Unit unit{.id = 1, .name = "gram"};

        std::vector<Ingredient> ingredients = {
            {.food = food, .unitMultiplier = 1.5, .unit = unit}
        };

        double result = calculator.calculateTotalFatGrams(ingredients);
        CHECK(result == Approx(121.5).epsilon(0.01));
    }
}

TEST_CASE("MacroCalculator - calculateTotalProteinGrams", "[MacroCalculator]") {
    MacroCalculator calculator;

    SECTION("calculates total protein from multiple ingredients") {
        Food food1{.id = 1, .name = "Chicken", .fat = 3, .protein = 31, .carb = 0, 
                   .calories = 165, .quantity = 100.0, .unit_id = 1, .popularity = 10};
        Food food2{.id = 2, .name = "Egg", .fat = 11, .protein = 13, .carb = 1, 
                   .calories = 155, .quantity = 100.0, .unit_id = 1, .popularity = 8};
        
        Unit unit1{.id = 1, .name = "gram"};

        std::vector<Ingredient> ingredients = {
            {.food = food1, .unitMultiplier = 2.0, .unit = unit1},
            {.food = food2, .unitMultiplier = 1.5, .unit = unit1}
        };

        double result = calculator.calculateTotalProteinGrams(ingredients);
        
        // Chicken: 31g * 2.0 = 62g
        // Egg: 13g * 1.5 = 19.5g
        // Total: 81.5g
        CHECK(result == Approx(81.5).epsilon(0.01));
    }

    SECTION("handles empty ingredients list") {
        std::vector<Ingredient> ingredients;
        double result = calculator.calculateTotalProteinGrams(ingredients);
        CHECK(result == 0.0);
    }
}

TEST_CASE("MacroCalculator - calculateTotalCarbGrams", "[MacroCalculator]") {
    MacroCalculator calculator;

    SECTION("calculates total carbs from multiple ingredients") {
        Food food1{.id = 1, .name = "Rice", .fat = 1, .protein = 4, .carb = 45, 
                   .calories = 206, .quantity = 100.0, .unit_id = 1, .popularity = 5};
        Food food2{.id = 2, .name = "Pasta", .fat = 2, .protein = 13, .carb = 75, 
                   .calories = 371, .quantity = 100.0, .unit_id = 1, .popularity = 7};
        
        Unit unit1{.id = 1, .name = "gram"};

        std::vector<Ingredient> ingredients = {
            {.food = food1, .unitMultiplier = 1.0, .unit = unit1},
            {.food = food2, .unitMultiplier = 2.0, .unit = unit1}
        };

        double result = calculator.calculateTotalCarbGrams(ingredients);
        
        // Rice: 45g * 1.0 = 45g
        // Pasta: 75g * 2.0 = 150g
        // Total: 195g
        CHECK(result == Approx(195.0).epsilon(0.01));
    }

    SECTION("handles empty ingredients list") {
        std::vector<Ingredient> ingredients;
        double result = calculator.calculateTotalCarbGrams(ingredients);
        CHECK(result == 0.0);
    }
}

TEST_CASE("MacroCalculator - calculateRecipeMacros", "[MacroCalculator]") {
    MacroCalculator calculator;

    SECTION("calculates recipe macros for single serving") {
        Food food1{.id = 1, .name = "Chicken", .fat = 3, .protein = 31, .carb = 0, 
                   .calories = 165, .quantity = 100.0, .unit_id = 1, .popularity = 10};
        Food food2{.id = 2, .name = "Rice", .fat = 1, .protein = 4, .carb = 45, 
                   .calories = 206, .quantity = 100.0, .unit_id = 1, .popularity = 5};
        
        Unit unit1{.id = 1, .name = "gram"};

        std::vector<Ingredient> ingredients = {
            {.food = food1, .unitMultiplier = 2.0, .unit = unit1},  // 200g chicken
            {.food = food2, .unitMultiplier = 1.5, .unit = unit1}   // 150g rice
        };

        // Recipe makes 2 servings, calculate for 1 serving
        CalculatedMacros result = calculator.calculateRecipeMacros(2, ingredients, 1.0);

        // Total fat: (3 * 2.0) + (1 * 1.5) = 7.5g
        // Per serving: 7.5 / 2 = 3.75g
        // Total protein: (31 * 2.0) + (4 * 1.5) = 68g
        // Per serving: 68 / 2 = 34g
        // Total carb: (0 * 2.0) + (45 * 1.5) = 67.5g
        // Per serving: 67.5 / 2 = 33.75g
        
        CHECK(result.fatGrams == Approx(3.75).epsilon(0.01));
        CHECK(result.proteinGrams == Approx(34.0).epsilon(0.01));
        CHECK(result.carbGrams == Approx(33.75).epsilon(0.01));
        
        // Calories: (3.75 * 9) + (34 * 4) + (33.75 * 4) = 33.75 + 136 + 135 = 304.75
        CHECK(result.calories == Approx(304.75).epsilon(0.01));
    }

    SECTION("calculates recipe macros with multiplier") {
        Food food1{.id = 1, .name = "Pasta", .fat = 2, .protein = 13, .carb = 75, 
                   .calories = 371, .quantity = 100.0, .unit_id = 1, .popularity = 7};
        
        Unit unit1{.id = 1, .name = "gram"};

        std::vector<Ingredient> ingredients = {
            {.food = food1, .unitMultiplier = 4.0, .unit = unit1}  // 400g pasta total
        };

        // Recipe makes 4 servings, calculate for 2 servings
        CalculatedMacros result = calculator.calculateRecipeMacros(4, ingredients, 2.0);

        // Total fat: 2 * 4.0 = 8g
        // Per serving: 8 / 4 = 2g
        // Times multiplier: 2 * 2.0 = 4g
        // Total protein: 13 * 4.0 = 52g
        // Per serving: 52 / 4 = 13g
        // Times multiplier: 13 * 2.0 = 26g
        // Total carb: 75 * 4.0 = 300g
        // Per serving: 300 / 4 = 75g
        // Times multiplier: 75 * 2.0 = 150g
        
        CHECK(result.fatGrams == Approx(4.0).epsilon(0.01));
        CHECK(result.proteinGrams == Approx(26.0).epsilon(0.01));
        CHECK(result.carbGrams == Approx(150.0).epsilon(0.01));
        
        // Calories: (4 * 9) + (26 * 4) + (150 * 4) = 36 + 104 + 600 = 740
        CHECK(result.calories == Approx(740).epsilon(0.01));
    }

    SECTION("handles recipe with many ingredients") {
        Food chicken{.id = 1, .name = "Chicken", .fat = 3, .protein = 31, .carb = 0, 
                     .calories = 165, .quantity = 100.0, .unit_id = 1, .popularity = 10};
        Food rice{.id = 2, .name = "Rice", .fat = 1, .protein = 4, .carb = 45, 
                  .calories = 206, .quantity = 100.0, .unit_id = 1, .popularity = 5};
        Food oil{.id = 3, .name = "Oil", .fat = 100, .protein = 0, .carb = 0, 
                 .calories = 884, .quantity = 100.0, .unit_id = 1, .popularity = 3};
        Food vegetables{.id = 4, .name = "Broccoli", .fat = 0, .protein = 3, .carb = 7, 
                        .calories = 34, .quantity = 100.0, .unit_id = 1, .popularity = 6};
        
        Unit unit1{.id = 1, .name = "gram"};

        std::vector<Ingredient> ingredients = {
            {.food = chicken, .unitMultiplier = 3.0, .unit = unit1},
            {.food = rice, .unitMultiplier = 2.0, .unit = unit1},
            {.food = oil, .unitMultiplier = 0.2, .unit = unit1},
            {.food = vegetables, .unitMultiplier = 1.5, .unit = unit1}
        };

        CalculatedMacros result = calculator.calculateRecipeMacros(4, ingredients, 1.0);

        // Total fat: (3*3) + (1*2) + (100*0.2) + (0*1.5) = 9 + 2 + 20 + 0 = 31g
        // Per serving: 31 / 4 = 7.75g
        CHECK(result.fatGrams == Approx(7.75).epsilon(0.01));
        
        // Total protein: (31*3) + (4*2) + (0*0.2) + (3*1.5) = 93 + 8 + 0 + 4.5 = 105.5g
        // Per serving: 105.5 / 4 = 26.375g
        CHECK(result.proteinGrams == Approx(26.375).epsilon(0.01));
        
        // Total carb: (0*3) + (45*2) + (0*0.2) + (7*1.5) = 0 + 90 + 0 + 10.5 = 100.5g
        // Per serving: 100.5 / 4 = 25.125g
        CHECK(result.carbGrams == Approx(25.125).epsilon(0.01));
    }

    SECTION("handles fractional servings") {
        Food food{.id = 1, .name = "Pasta", .fat = 2, .protein = 13, .carb = 75, 
                  .calories = 371, .quantity = 100.0, .unit_id = 1, .popularity = 7};
        Unit unit{.id = 1, .name = "gram"};

        std::vector<Ingredient> ingredients = {
            {.food = food, .unitMultiplier = 2.0, .unit = unit}
        };

        // Recipe makes 1.5 servings
        CalculatedMacros result = calculator.calculateRecipeMacros(1.5, ingredients, 1.0);

        // Total fat: 2 * 2.0 = 4g
        // Per serving: 4 / 1.5 = 2.666...g
        CHECK(result.fatGrams == Approx(2.666).epsilon(0.01));
        
        // Total protein: 13 * 2.0 = 26g
        // Per serving: 26 / 1.5 = 17.333...g
        CHECK(result.proteinGrams == Approx(17.333).epsilon(0.01));
        
        // Total carb: 75 * 2.0 = 150g
        // Per serving: 150 / 1.5 = 100g
        CHECK(result.carbGrams == Approx(100.0).epsilon(0.01));
    }
}
