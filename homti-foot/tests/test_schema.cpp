// ---------------------------------------------------------------------------
// Schema tests: data/balance.json must stay consistent with
// docs/schemas/balance.schema.json, and both must stay consistent with what
// the loader actually reads. A tunable that exists in one and not the other
// is a bug that would otherwise only show up as a silent fallback.
// ---------------------------------------------------------------------------
#include <catch.hpp>

#include <fstream>
#include <string>

#include "third_party/nlohmann/json.hpp"

using nlohmann::json;

namespace {

json readJson(const std::string& path) {
    std::ifstream in(path);
    REQUIRE(in.good());
    json j;
    in >> j;
    return j;
}

/// Every key of `node` must be declared in `declared` (schema `properties`).
void requireDeclared(const json& node, const json& declared, const std::string& where) {
    REQUIRE(node.is_object());
    for (auto it = node.begin(); it != node.end(); ++it) {
        const std::string& key = it.key();
        if (key == "$schema" || key == "_comment") {
            continue;
        }
        INFO("key '" << key << "' in section '" << where << "'");
        REQUIRE(declared.contains(key));
    }
}

} // namespace

TEST_CASE("balance.json points at the schema that documents it") {
    const json balance = readJson("data/balance.json");
    REQUIRE(balance.contains("$schema"));
    // $schema is relative to the JSON file itself (data/), not to the CWD
    const std::string declared = balance["$schema"].get<std::string>();
    REQUIRE(declared == "../docs/schemas/balance.schema.json");

    std::ifstream probe("data/" + declared);
    REQUIRE(probe.good());
}

TEST_CASE("the balance schema parses and requires the sections we ship") {
    const json schema = readJson("docs/schemas/balance.schema.json");
    REQUIRE(schema["$schema"].get<std::string>().find("json-schema.org") != std::string::npos);

    const json& required = schema["required"];
    REQUIRE(required.is_array());
    for (const json& section : required) {
        INFO("required section '" << section.get<std::string>() << "'");
        REQUIRE(schema["properties"].contains(section.get<std::string>()));
    }
}

TEST_CASE("every shipped balance section is declared by the schema") {
    const json balance = readJson("data/balance.json");
    const json schema = readJson("docs/schemas/balance.schema.json");
    const json& declared = schema["properties"];

    requireDeclared(balance, declared, "<root>");
}

TEST_CASE("every key inside a declared section is declared too") {
    const json balance = readJson("data/balance.json");
    const json schema = readJson("docs/schemas/balance.schema.json");
    const json& declared = schema["properties"];

    for (auto it = balance.begin(); it != balance.end(); ++it) {
        const std::string& section = it.key();
        if (section == "$schema" || section == "_comment") {
            continue;
        }
        if (!it.value().is_object()) {
            continue;
        }
        // sections that use patternProperties (surfaces) are checked by their
        // own test below
        if (!declared.contains(section) || !declared[section].contains("properties")) {
            continue;
        }
        requireDeclared(it.value(), declared[section]["properties"], section);
    }
}

TEST_CASE("surface materials all expose the three physical coefficients") {
    const json balance = readJson("data/balance.json");
    const json& surfaces = balance["physics"]["surfaces"];
    REQUIRE(surfaces.is_object());
    REQUIRE(surfaces.size() >= 3);

    for (auto it = surfaces.begin(); it != surfaces.end(); ++it) {
        const std::string& name = it.key();
        const json& s = it.value();
        INFO("surface '" << name << "'");
        REQUIRE(s.contains("restitution"));
        REQUIRE(s.contains("friction"));
        REQUIRE(s.contains("rolling_resistance"));
        REQUIRE(s["restitution"].get<double>() >= 0.0);
        REQUIRE(s["restitution"].get<double>() <= 1.0);
        REQUIRE(s["rolling_resistance"].get<double>() >= 0.0);
    }
}

TEST_CASE("tunables stay inside the ranges the engine assumes") {
    const json balance = readJson("data/balance.json");

    const double tickHz = balance["match"]["tick_hz"].get<double>();
    REQUIRE(tickHz >= 30.0);
    REQUIRE(tickHz <= 240.0);

    const double gravity = balance["physics"]["ball"]["gravity_mps2"].get<double>();
    REQUIRE(gravity > 0.0);
    REQUIRE(gravity <= 30.0);

    const double magnus = balance["physics"]["ball"]["magnus_coefficient"].get<double>();
    REQUIRE(magnus >= 0.0);
    REQUIRE(magnus <= 0.5);

    const double walk = balance["player"]["walk_speed"].get<double>();
    const double jog = balance["player"]["jog_speed"].get<double>();
    const double sprint = balance["player"]["sprint_speed"].get<double>();
    REQUIRE(walk > 0.0);
    REQUIRE(jog > walk);
    REQUIRE(sprint > jog);

    const double exhausted = balance["player"]["stamina_exhausted_at"].get<double>();
    const double recovered = balance["player"]["stamina_recovered_at"].get<double>();
    REQUIRE(exhausted >= 0.0);
    REQUIRE(recovered > exhausted); // hysteresis, never a single threshold

    REQUIRE(balance["match"]["map_length_m"].get<double>() >
            balance["match"]["map_width_m"].get<double>());
}

TEST_CASE("the loader reads every key the schema declares as required") {
    // If the schema marks a key required, the C++ loader must know about it,
    // otherwise the documented tunable silently does nothing.
    const json schema = readJson("docs/schemas/balance.schema.json");
    const json& required = schema["required"];
    REQUIRE(required.is_array());

    std::ifstream loader("src/data/balance.cpp");
    REQUIRE(loader.good());
    const std::string source((std::istreambuf_iterator<char>(loader)),
                             std::istreambuf_iterator<char>());

    for (const json& section : required) {
        const std::string name = section.get<std::string>();
        INFO("section '" << name << "' must appear in the loader");
        REQUIRE(source.find("root.contains(\"" + name + "\")") != std::string::npos);
    }
}
