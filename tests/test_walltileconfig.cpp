#include <filesystem>
#include <fstream>
#include <string>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "wl_walltileconfig.h"
using namespace TileShooterExport;

TEST(WallTileConfig, WritesExpectedJsonShape)
{
    WallTileConfig config;
    config.texturePageCount = 2;

    WallTileTextures wall;
    wall.all = "wall001";
    wall.horizontal = "wall001";
    wall.vertical = "wall002";
    config.wallTiles[1] = wall;

    WallTileTextures door;
    door.all = "wall003";
    door.isVerticalDoor = false;
    config.doorTiles[1] = door;

    WallTileTextures doorSide;
    doorSide.all = "wall005";
    config.doorSideTiles[1] = doorSide;

    FloorTileTextures floor;
    floor.all = "wall007";
    floor.up = "wall007";
    floor.down = "wall008";
    config.floorTiles[5] = floor;

    config.PMSpriteStart = 100;
    config.spriteNames = {"SPR_DEMO", "SPR_DEATHCAM", "SPR_STAT_0"};

    const auto path = std::filesystem::temp_directory_path() / "legacyeditor_walltileconfig_test.json";
    ASSERT_TRUE(config.saveConfig(path.string()));

    std::ifstream fs(path);
    ASSERT_TRUE(fs.is_open());

    nlohmann::json json;
    fs >> json;

    EXPECT_EQ(json["texture_names"]["wall001"], "1.png");
    EXPECT_EQ(json["texture_names"]["wall002"], "2.png");
    EXPECT_EQ(json["wall_tiles"]["1"]["all"], "wall001");
    EXPECT_EQ(json["wall_tiles"]["1"]["horizontal"], "wall001");
    EXPECT_EQ(json["wall_tiles"]["1"]["vertical"], "wall002");
    EXPECT_EQ(json["door_tiles"]["1"]["all"], "wall003");
    EXPECT_FALSE(json["door_tiles"]["1"]["isVerticalDoor"].get<bool>());
    EXPECT_EQ(json["doorside_tiles"]["1"]["all"], "wall005");
    EXPECT_EQ(json["floor_tiles"]["5"]["all"], "wall007");
    EXPECT_EQ(json["floor_tiles"]["5"]["up"], "wall007");
    EXPECT_EQ(json["floor_tiles"]["5"]["down"], "wall008");

    // shading_parameters
    EXPECT_EQ(json["shading_parameters"]["SHADING_NORMAL"]["fallOff"], 12.0);
    EXPECT_EQ(json["shading_parameters"]["SHADING_NORMAL"]["intensity"], 1.0);
    EXPECT_EQ(json["shading_parameters"]["SHADING_DARK"]["fallOff"], 64.0);
    EXPECT_EQ(json["shading_parameters"]["SHADING_DARK"]["intensity"], 0.6);
    EXPECT_EQ(json["shading_parameters"]["SHADING_NONE"]["fallOff"], 0.0);
    EXPECT_EQ(json["shading_parameters"]["SHADING_NONE"]["intensity"], 1.5);

    // sprite_map
    EXPECT_EQ(json["sprite_map"]["ordered"][0]["name"], "SPR_DEMO");
    EXPECT_EQ(json["sprite_map"]["ordered"][0]["texture"], "wall100");
    EXPECT_EQ(json["sprite_map"]["ordered"][1]["name"], "SPR_DEATHCAM");
    EXPECT_EQ(json["sprite_map"]["ordered"][1]["texture"], "wall101");
    EXPECT_EQ(json["sprite_map"]["ordered"][2]["name"], "SPR_STAT_0");
    EXPECT_EQ(json["sprite_map"]["ordered"][2]["texture"], "wall102");

    std::filesystem::remove(path);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
