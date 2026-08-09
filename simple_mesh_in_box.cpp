#include "simple_mesh_in_box.h"

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>
#include <vector>

namespace smbox {

namespace {

const char* SIMPLE_MESH_IN_BOX_CONFIG_EXT = ".txt";
const char* SIMPLE_MESH_IN_BOX_PLT_EXT = ".dat"; // ASCII Tecplot mesh data 
const char* SIMPLE_MESH_IN_BOX_BOUND_TYPES_SUFFIX = "_bound_types.txt";

const char* SIMPLE_BOX_FACE_TYPE_KEYS[SIMPLE_BOX_FACE_TYPE_COUNT] = {
    "x_min", "x_max", "y_min", "y_max", "z_min", "z_max"
};

char pathSeparator(const std::string& path)
{
    return (path.find('\\') != std::string::npos) ? '\\' : '/';
}

std::string pathLocalName(const std::string& path, char sep)
{
    const size_t pos = path.find_last_of(sep);
    if (pos == std::string::npos)
        return path;
    return path.substr(pos + 1);
}

std::string pathParentName(const std::string& path, char sep)
{
    const size_t pos = path.find_last_of(sep);
    if (pos == std::string::npos)
        return std::string();
    return path.substr(0, pos);
}

std::string pathJoinNames(const std::string& dir, const std::string& name, char sep)
{
    if (dir.empty())
        return name;
    if (dir.back() == sep)
        return dir + name;
    return dir + sep + name;
}

std::string simpleMeshInBoxBasePath(const SimpleMeshInBoxProjectKey& project_key)
{
    return pathJoinNames(project_key.dir, project_key.project_name, pathSeparator(project_key.dir));
}

std::string simpleMeshInBoxConfigPath(const SimpleMeshInBoxProjectKey& project_key)
{
    return simpleMeshInBoxBasePath(project_key) + SIMPLE_MESH_IN_BOX_CONFIG_EXT;
}

std::string simpleMeshInBoxPltPath(const SimpleMeshInBoxProjectKey& project_key)
{
    return simpleMeshInBoxBasePath(project_key) + SIMPLE_MESH_IN_BOX_PLT_EXT;
}

std::string simpleMeshInBoxBoundTypesPath(const SimpleMeshInBoxProjectKey& project_key)
{
    return simpleMeshInBoxBasePath(project_key) + SIMPLE_MESH_IN_BOX_BOUND_TYPES_SUFFIX;
}

[[noreturn]] void failParse(const std::string& file_path, uint line_number, const std::string& message)
{
    std::cout << "\nError while reading " << file_path << " at line " << line_number
        << ": " << message << "\n";
    std::exit(141);
}

bool readLine(std::ifstream& in, uint& line_number, std::istringstream& iss)
{
    std::string line;
    while (std::getline(in, line)) {
        ++line_number;

        std::istringstream probe;
        probe.str(line);
        std::string first_token;
        probe >> first_token;
        if (first_token.empty())
            continue;

        iss.clear();
        iss.str(line);
        return true;
    }
    return false;
}

std::string splitKeyValueToken(std::string token, std::string& value_from_equals)
{
    const size_t eq_pos = token.find('=');
    if (eq_pos == std::string::npos)
        return token;

    value_from_equals = token.substr(eq_pos + 1);
    return token.substr(0, eq_pos);
}

bool matchRefinementKey(const std::string& key, const char* expected)
{
    if (key == expected)
        return true;

    if (expected == std::string("x_refinement"))
        return key == "x_refinemet" || key == "x_refinment" || key == "x_refimenet";
    if (expected == std::string("y_refinement"))
        return key == "y_refinemet" || key == "y_refinment" || key == "y_refimenet";
    if (expected == std::string("z_refinement"))
        return key == "z_refinemet" || key == "z_refinment" || key == "z_refimenet";

    return false;
}

void expectSection(std::ifstream& in, uint& line_number, const std::string& file_path,
    const char* section_name)
{
    std::istringstream iss;
    std::string key;

    if (!readLine(in, line_number, iss))
        failParse(file_path, line_number, std::string("expected section '") + section_name + "'");

    iss >> key;
    if (key != section_name)
        failParse(file_path, line_number, std::string("expected section '") + section_name + "'");
}

void readBoxSize(std::ifstream& in, uint& line_number, const std::string& file_path,
    const char* key_name, double& value)
{
    std::istringstream iss;
    std::string key;

    if (!readLine(in, line_number, iss))
        failParse(file_path, line_number, std::string("expected '") + key_name + "' in box_sizes");

    iss >> key >> value;
    if (key != key_name || iss.fail())
        failParse(file_path, line_number, std::string("expected '") + key_name + " <value>'");
}

void readOriginCoord(std::ifstream& in, uint& line_number, const std::string& file_path,
    const char* key_name, double& value)
{
    std::istringstream iss;
    std::string key;

    if (!readLine(in, line_number, iss))
        failParse(file_path, line_number, std::string("expected '") + key_name + "' in origin");

    iss >> key >> value;
    if (key != key_name || iss.fail())
        failParse(file_path, line_number, std::string("expected '") + key_name + " <value>'");
}

void readCellNum(std::ifstream& in, uint& line_number, const std::string& file_path,
    const char* axis_name, uint& value)
{
    std::istringstream iss;
    std::string key;

    if (!readLine(in, line_number, iss))
        failParse(file_path, line_number, std::string("expected '") + axis_name + "' in cell_nums");

    iss >> key >> value;
    if (key != axis_name || iss.fail())
        failParse(file_path, line_number, std::string("expected '") + axis_name + " <count>'");
}

void readBoundName(std::ifstream& in, uint& line_number, const std::string& file_path,
    const char* bound_key, std::string& value)
{
    std::istringstream iss;
    std::string key;

    if (!readLine(in, line_number, iss))
        failParse(file_path, line_number, std::string("expected '") + bound_key + "' in bound_names");

    iss >> key >> value;
    if (key != bound_key || iss.fail() || value.empty())
        failParse(file_path, line_number, std::string("expected '") + bound_key + " <name>'");
}

void readBlockName(std::ifstream& in, uint& line_number, const std::string& file_path,
    std::string& value)
{
    std::istringstream iss;

    if (!readLine(in, line_number, iss))
        failParse(file_path, line_number, "expected block name in block_name");

    iss >> value;
    if (iss.fail() || value.empty())
        failParse(file_path, line_number, "expected block name in block_name");
}

void readPowerValue(std::ifstream& in, uint& line_number, const std::string& file_path,
    const char* key_name, double& value)
{
    std::istringstream iss;
    std::string key;

    if (!readLine(in, line_number, iss))
        failParse(file_path, line_number, std::string("expected '") + key_name + "' after cell_nums");

    iss >> key >> value;
    if (key != key_name || iss.fail() || value <= 0.0)
        failParse(file_path, line_number, std::string("expected '") + key_name + " <positive value>'");
}

void readCellWidth(std::ifstream& in, uint& line_number, const std::string& file_path, const char* key_name, double& value) {
    std::istringstream iss;
    std::string key;
    if (!readLine(in, line_number, iss)) {
        failParse(file_path, line_number, std::string("expected '") + key_name + "' after powers");
    }

    iss >> key >> value;
    if (key != key_name || iss.fail() || value <= 0.0)
        failParse(file_path, line_number, std::string("expected '") + key_name + " <positive value>'");
}

SimpleMeshAxisRefinement parseAxisRefinement(const std::string& file_path, uint line_number,
    const std::string& value)
{
    if (value == "min")
        return SIMPLE_MESH_AXIS_REFINEMENT_MIN;
    if (value == "max")
        return SIMPLE_MESH_AXIS_REFINEMENT_MAX;
    if (value == "symmetric")
        return SIMPLE_MESH_AXIS_REFINEMENT_SYMMETRIC;
    if (value == "none")
        return SIMPLE_MESH_AXIS_REFINEMENT_NONE;
    

    failParse(file_path, line_number,
        "expected refinement mode 'min', 'max','symmetric' or 'none', got '" + value + "'");
}

void readAxisRefinement(std::ifstream& in, uint& line_number, const std::string& file_path,
    const char* key_name, SimpleMeshAxisRefinement& value)
{
    std::istringstream iss;
    std::string key_token;
    std::string mode;
    std::string value_from_equals;

    if (!readLine(in, line_number, iss))
        failParse(file_path, line_number, std::string("expected '") + key_name + "' after cell_nums");

    iss >> key_token;
    if (iss.fail() || key_token.empty())
        failParse(file_path, line_number, std::string("expected '") + key_name + " <mode>'");

    const std::string key = splitKeyValueToken(key_token, value_from_equals);
    if (!matchRefinementKey(key, key_name)) {
        failParse(file_path, line_number,
            std::string("expected '") + key_name + " <mode>', got key '" + key_token + "'");
    }

    if (!value_from_equals.empty())
        mode = value_from_equals;
    else if (!(iss >> mode)) {
        if (!readLine(in, line_number, iss) || !(iss >> mode))
            failParse(file_path, line_number, std::string("expected '") + key_name + " <mode>'");
    }

    if (mode.empty())
        failParse(file_path, line_number, std::string("expected '") + key_name + " <mode>'");

    value = parseAxisRefinement(file_path, line_number, mode);
}

SimpleMeshRefinementFunction parseRefinementFunction(const std::string& file_path,
    uint line_number, const std::string& value)
{
    if (value == "power_law")
        return SIMPLE_MESH_REFINEMENT_FUNCTION_POWER_LAW;
    if (value == "tangent_hyperbolic")
        return SIMPLE_MESH_REFINEMENT_FUNCTION_TANGENT_HYPERBOLIC;
    if (value == "progression")
        return SIMPLE_MESH_REFINEMENT_FUNCTION_PROGRESSION;
    failParse(file_path, line_number,
        "expected refinement function 'power_law', 'tangent_hyperbolic' or 'progression' got '" + value + "'");
}

void readRefinementFunction(std::istringstream& iss, uint line_number,
    const std::string& file_path, const char* key_name,
    SimpleMeshRefinementFunction& function)
{
    std::string key_token;
    std::string value;
    std::string value_from_equals;
    iss >> key_token;
    if (iss.fail())
        failParse(file_path, line_number,
            std::string("refinement law is not specified; expected '") + key_name + " <function>'");

    const std::string key = splitKeyValueToken(key_token, value_from_equals);
    if (key != key_name)
        failParse(file_path, line_number,
            std::string("refinement law is not specified; expected '") + key_name + " <function>'");

    if (!value_from_equals.empty())
        value = value_from_equals;
    else
        iss >> value;
    if (iss.fail() || value.empty())
        failParse(file_path, line_number,
            std::string("refinement law is not specified for '") + key_name + "'");

    function = parseRefinementFunction(file_path, line_number, value);
}

void readPowerValue(std::istringstream& iss, uint line_number,
    const std::string& file_path, const char* key_name, double& value)
{
    std::string key_token;
    std::string value_from_equals;
    iss >> key_token;
    const std::string key = splitKeyValueToken(key_token, value_from_equals);

    if (!value_from_equals.empty()) {
        std::istringstream value_iss(value_from_equals);
        value_iss >> value;
        if (value_iss.fail())
            failParse(file_path, line_number,
                std::string("expected '") + key_name + " <positive value>'");
    }
    else {
        iss >> value;
    }

    if (key != key_name || iss.fail() || value <= 0.0)
        failParse(file_path, line_number,
            std::string("expected '") + key_name + " <positive value>'");
}

void readRefinementSettings(std::ifstream& in, uint& line_number,
    const std::string& file_path, SimpleMeshInBoxParams& params,
    std::istringstream& first_iss)
{
    std::istringstream probe(first_iss.str());
    std::string first_key_token;
    std::string value_from_equals;
    probe >> first_key_token;
    const std::string first_key = splitKeyValueToken(first_key_token, value_from_equals);

    std::istringstream iss;
    if (first_key == "x_refinement_function") {
        readRefinementFunction(first_iss, line_number, file_path,
            "x_refinement_function", params.x_refinement_function);

        if (!readLine(in, line_number, iss))
            failParse(file_path, line_number,
                "expected 'y_refinement_function <function>'");
        readRefinementFunction(iss, line_number, file_path,
            "y_refinement_function", params.y_refinement_function);

        if (!readLine(in, line_number, iss))
            failParse(file_path, line_number,
                "expected 'z_refinement_function <function>'");
        readRefinementFunction(iss, line_number, file_path,
            "z_refinement_function", params.z_refinement_function);

        readPowerValue(in, line_number, file_path, "power_x", params.power_x);
    }
    else {
        std::cout << "Refinement law is not explicitly specified; "
            "using power_law by default for all axes.\n";
        params.x_refinement_function = SIMPLE_MESH_REFINEMENT_FUNCTION_POWER_LAW;
        params.y_refinement_function = SIMPLE_MESH_REFINEMENT_FUNCTION_POWER_LAW;
        params.z_refinement_function = SIMPLE_MESH_REFINEMENT_FUNCTION_POWER_LAW;
        readPowerValue(first_iss, line_number, file_path, "power_x", params.power_x);
    }

    readPowerValue(in, line_number, file_path, "power_y", params.power_y);
    readPowerValue(in, line_number, file_path, "power_z", params.power_z);
    if (params.x_refinement_function == SIMPLE_MESH_REFINEMENT_FUNCTION_PROGRESSION) {
        readCellWidth(in, line_number, file_path, "first_cell_width_x", params.first_cell_width_x);
    }
    if (params.y_refinement_function == SIMPLE_MESH_REFINEMENT_FUNCTION_PROGRESSION) {
        readCellWidth(in, line_number, file_path, "first_cell_width_y", params.first_cell_width_y);
    }
    if (params.z_refinement_function == SIMPLE_MESH_REFINEMENT_FUNCTION_PROGRESSION) {
        readCellWidth(in, line_number, file_path, "first_cell_width_z", params.first_cell_width_z);
    }
    readAxisRefinement(in, line_number, file_path, "x_refinement", params.x_refinement);
    readAxisRefinement(in, line_number, file_path, "y_refinement", params.y_refinement);
    readAxisRefinement(in, line_number, file_path, "z_refinement", params.z_refinement);
}

void writeSimpleMeshInBoxBoundTypes(const SimpleMeshInBoxProjectKey& project_key,
    const std::vector<std::pair<uint, std::string>>& face_names)
{
    const std::string file_path = simpleMeshInBoxBoundTypesPath(project_key);
    std::ofstream out(file_path.c_str());
    if (!out) {
        std::cout << "\nCan't open " << file_path << "\n";
        std::exit(141);
    }

    out << "face_type_index bound_key bound_name\n";
    for (uint type_index = 0; type_index < SIMPLE_BOX_FACE_TYPE_COUNT; ++type_index) {
        out << type_index << " "
            << SIMPLE_BOX_FACE_TYPE_KEYS[type_index] << " "
            << face_names[type_index].second << "\n";
    }
}

void fillRefinedCoordsFromMin(double coord_min, double length, uint segment_cell_count,
    SimpleMeshRefinementFunction function, const std::vector<double>& parameters,
    std::vector<double>& segment_coords)
{
    segment_coords.resize(segment_cell_count + 1);
    segment_coords[0] = coord_min;
    segment_coords[segment_cell_count] = coord_min + length;

    if (segment_cell_count <= 1)
        return;

    const double n = (double)segment_cell_count;

    for (uint i = 1; i < segment_cell_count; ++i)
        segment_coords[i] = coord_min + length
            * refinementCoordinate((double)i / n, function, length, segment_cell_count, parameters);
}

void fillRefinedCoordsFromMax(double coord_min, double length, uint segment_cell_count,
    SimpleMeshRefinementFunction function, const std::vector<double>& parameters,
    std::vector<double>& segment_coords)
{
    segment_coords.resize(segment_cell_count + 1);
    segment_coords[0] = coord_min;
    segment_coords[segment_cell_count] = coord_min + length;

    if (segment_cell_count <= 1)
        return;

    const double coord_max = coord_min + length;
    const double n = (double)segment_cell_count;

    for (uint i = 1; i < segment_cell_count; ++i)
        segment_coords[i] = coord_max - length
            * refinementCoordinate((double)(segment_cell_count - i) / n, function, length, segment_cell_count, parameters);
}

void fillRefinedCoordsFromSym(double coord_min, double length, uint segment_cell_count,
    SimpleMeshRefinementFunction function, const std::vector<double>& parameters,
    std::vector<double>& segment_coords) 
{
    segment_coords.resize(segment_cell_count + 1);

    const uint half_count = segment_cell_count / 2;
    const uint other_half_count = segment_cell_count - half_count;
    const double half_length = length * 0.5;
    const double coord_max = coord_min + length;

    segment_coords[0] = coord_min;
    segment_coords[segment_cell_count] = coord_max;
    segment_coords[half_count] = (coord_max + coord_min)/2.0;

    if (segment_cell_count <= 1)
        return;
  
    for (uint i = 1; i < half_count; ++i)
        segment_coords[i] = coord_min + half_length
            * refinementCoordinate((double)i / half_count, function, half_length, half_count, parameters);
    
    for (uint i = 1; i < other_half_count; ++i)
        segment_coords[half_count + i] = coord_max - half_length
            * refinementCoordinate((double)(other_half_count - i) / other_half_count, function, half_length, other_half_count, parameters);
}

const char* refinementFunctionName(SimpleMeshRefinementFunction function)
{   
    switch(function) {
        case SIMPLE_MESH_REFINEMENT_FUNCTION_TANGENT_HYPERBOLIC:
            return "tangent_hyperbolic";
        case SIMPLE_MESH_REFINEMENT_FUNCTION_PROGRESSION:
            return "progression";
        default:
            return "power_law";
    }
}

const char* axisRefinementName(SimpleMeshAxisRefinement refinement)
{
    switch (refinement) {
    case SIMPLE_MESH_AXIS_REFINEMENT_MIN:
        return "min";
    case SIMPLE_MESH_AXIS_REFINEMENT_MAX:
        return "max";
    case SIMPLE_MESH_AXIS_REFINEMENT_SYMMETRIC:
        return "symmetric";
    default:
        return "none";
    }
}

[[noreturn]] void failProjectKey(const std::string& message)
{
    std::cout << "\n" << message << "\n";
    std::cout << "Usage: --mode=vmesh_simple_box <catalog_dir>/<project_name>\n";
    std::exit(141);
}

SimpleMeshInBoxProjectKey parseSimpleMeshInBoxProjectKey(const std::string& path)
{
    if (path.empty())
        failProjectKey("path must be non-empty");

    const char sep = pathSeparator(path);

    SimpleMeshInBoxProjectKey project_key;
    project_key.project_name = pathLocalName(path, sep);
    project_key.dir = pathParentName(path, sep);

    if (project_key.project_name.empty() || project_key.dir.empty())
        failProjectKey("invalid path (expected <catalog_dir>/<project_name>): " + path);

    return project_key;
}

uint computeProgressionCellCount(double length, double W, double p)
{
    if (p <= 1.0 || W <= 0.0 || W >= length) {
        std::cout << "Error: invalid progression parameters in computeProgressionCellCount\n";
        std::exit(141);
    }
    double ratio = length / W;
    double log_ratio = std::log(ratio);
    double log_p = std::log(p);
    double float_cell_count = log_ratio / log_p;
    return static_cast<uint>(std::ceil(float_cell_count)) + 1;
}


// Функция для проверки параметров фукнций распределения по осям
void validateAxis(const char* axis_name, SimpleMeshRefinementFunction func, SimpleMeshAxisRefinement refinement, double param, double first_cell_width, double length) {
    if (func == SIMPLE_MESH_REFINEMENT_FUNCTION_PROGRESSION) {
        if (param <= 1.0) {
                std::cout << "\nError: for " << axis_name << " progression, power must be > 1.0. Got " << param << "\n";
                std::exit(141);
        }
        double checking_length = (refinement == SIMPLE_MESH_AXIS_REFINEMENT_SYMMETRIC) ? length*0.5 : length;
        if (first_cell_width >= checking_length) {
                std::cout << "\nError: for " << axis_name << " progression, first_cell_width must be less than "
                          << (refinement == SIMPLE_MESH_AXIS_REFINEMENT_SYMMETRIC ? "half of " : "") << "the axis length.\n"
                          << "  Got first_cell_width=" << first_cell_width << ", axis length=" << length;
                if (refinement == SIMPLE_MESH_AXIS_REFINEMENT_SYMMETRIC) {
                    std::cout << " (half length=" << checking_length << ")";
                }
                std::cout << "\n";
                std::exit(141);     
        }
    }
}

void validateProgressionParams(const SimpleMeshInBoxParams& params) {
    validateAxis("x", params.x_refinement_function, params.x_refinement, params.power_x, params.first_cell_width_x, params.dx);
    validateAxis("y", params.y_refinement_function, params.y_refinement, params.power_y, params.first_cell_width_y, params.dy);
    validateAxis("z", params.z_refinement_function, params.z_refinement, params.power_z, params.first_cell_width_z, params.dz);
}
} // namespace



double refinementCoordinate(double normalized_coord,
    SimpleMeshRefinementFunction function, double length, uint segment_cell_count, const std::vector<double>& parameters)
{
    const double parameter = parameters[0];
    const double first_cell_width = parameters[1];
    if (function == SIMPLE_MESH_REFINEMENT_FUNCTION_TANGENT_HYPERBOLIC) {
        if (parameter < 1e-12)
            return normalized_coord;
        return 1.0 - std::tanh(parameter * (1.0 - normalized_coord))
            / std::tanh(parameter);
    }
    if (function == SIMPLE_MESH_REFINEMENT_FUNCTION_PROGRESSION) {
        return (first_cell_width/length) * std::pow(parameter, static_cast<double>(segment_cell_count)*normalized_coord - 1.0);
    }
    return std::pow(normalized_coord, parameter);
}

uint computeAxisNodeCoords(double coord_min, double coord_max, uint cell_count,
    SimpleMeshAxisRefinement refinement, SimpleMeshRefinementFunction function,
    const std::vector<double>& parameters, std::vector<double>& coords)
{   
    const double parameter = parameters[0];
    const double first_cell_width = parameters[1];
    const double length = coord_max - coord_min;

    // Будем возвращать cell_count, который будет другим, если мы выбрали progression сгущение
    uint correct_cell_count = cell_count;
    // Если none - оставляем количество ячеек не зависимо от progression
    if (function == SIMPLE_MESH_REFINEMENT_FUNCTION_PROGRESSION && refinement != SIMPLE_MESH_AXIS_REFINEMENT_NONE) {
        if (refinement == SIMPLE_MESH_AXIS_REFINEMENT_SYMMETRIC) {
            // Для sym progression нужно по другому посчтиать кол-во ячеек
            correct_cell_count = 2 * computeProgressionCellCount(length * 0.5, first_cell_width, parameter);
        } else {
            correct_cell_count = computeProgressionCellCount(length, first_cell_width, parameter);
        }       
    }

    if (correct_cell_count == 0) {
        std::cout << "Error: invalid cell count in computeAxisNodeCoords\n";
        std::exit(141);
    }
    coords.resize(correct_cell_count + 1);
    coords[0] = coord_min;
    coords[correct_cell_count] = coord_max;

    switch (refinement) {
        case SIMPLE_MESH_AXIS_REFINEMENT_NONE:
            for (uint i = 1; i < correct_cell_count; ++i)
                coords[i] = coord_min + length * (double)i / correct_cell_count;
            break;
        case SIMPLE_MESH_AXIS_REFINEMENT_MIN:
            fillRefinedCoordsFromMin(coord_min, length, correct_cell_count, function, parameters, coords);
            break;
        case SIMPLE_MESH_AXIS_REFINEMENT_MAX:
            fillRefinedCoordsFromMax(coord_min, length, correct_cell_count, function, parameters, coords);
            break;
        case SIMPLE_MESH_AXIS_REFINEMENT_SYMMETRIC:
            fillRefinedCoordsFromSym(coord_min, length, correct_cell_count, function, parameters, coords);
            break;
    }
    return correct_cell_count;
}


void readSimpleMeshInBoxParams(const SimpleMeshInBoxProjectKey& project_key, SimpleMeshInBoxParams& params)
{
    const std::string file_path = simpleMeshInBoxConfigPath(project_key);
    std::ifstream in(file_path.c_str());
    if (!in) {
        std::cout << "\nCan't open " << file_path << "\n";
        std::exit(141);
    }

    uint line_number = 0;

    expectSection(in, line_number, file_path, "box_sizes");
    readBoxSize(in, line_number, file_path, "dx", params.dx);
    readBoxSize(in, line_number, file_path, "dy", params.dy);
    readBoxSize(in, line_number, file_path, "dz", params.dz);

    expectSection(in, line_number, file_path, "cell_nums");
    readCellNum(in, line_number, file_path, "x", params.cell_num_x);
    readCellNum(in, line_number, file_path, "y", params.cell_num_y);
    readCellNum(in, line_number, file_path, "z", params.cell_num_z);

    std::istringstream iss;
    if (!readLine(in, line_number, iss))
        failParse(file_path, line_number,
            "refinement law is not specified; expected 'x_refinement_function <function>'");

    readRefinementSettings(in, line_number, file_path, params, iss);
    expectSection(in, line_number, file_path, "block_name");
    readBlockName(in, line_number, file_path, params.block_name);

    expectSection(in, line_number, file_path, "bound_names");
    readBoundName(in, line_number, file_path, "x_max", params.bound_x_max);
    readBoundName(in, line_number, file_path, "x_min", params.bound_x_min);
    readBoundName(in, line_number, file_path, "y_max", params.bound_y_max);
    readBoundName(in, line_number, file_path, "y_min", params.bound_y_min);
    readBoundName(in, line_number, file_path, "z_max", params.bound_z_max);
    readBoundName(in, line_number, file_path, "z_min", params.bound_z_min);

    std::istringstream origin_iss;
    std::string origin_section;
    if (readLine(in, line_number, origin_iss)) {
        origin_iss >> origin_section;
        if (origin_section != "origin")
            failParse(file_path, line_number, "expected optional section 'origin'");

        readOriginCoord(in, line_number, file_path, "x", params.origin_x);
        readOriginCoord(in, line_number, file_path, "y", params.origin_y);
        readOriginCoord(in, line_number, file_path, "z", params.origin_z);
    }
}

void buildStructuredBoxMesh(mesh& msh, SimpleMeshInBoxParams& params)
{
    uint nx = params.cell_num_x;
    uint ny = params.cell_num_y;
    uint nz = params.cell_num_z;

    if (nx == 0 || ny == 0 || nz == 0) {
        std::cout << "\nError: cell_nums must be greater than zero.\n";
        std::exit(141);
    }

    const double x_min = params.origin_x - 0.5 * params.dx;
    const double y_min = params.origin_y - 0.5 * params.dy;
    const double x_max = x_min + params.dx;
    const double y_max = y_min + params.dy;
    const double z_min = params.origin_z;
    const double z_max = z_min + params.dz;

    std::vector<double> x_coords;
    std::vector<double> y_coords;
    std::vector<double> z_coords;

    std::vector<double> parameters_x{params.power_x, params.first_cell_width_x};
    std::vector<double> parameters_y{params.power_y, params.first_cell_width_y};
    std::vector<double> parameters_z{params.power_z, params.first_cell_width_z};

    params.cell_num_x = computeAxisNodeCoords(x_min, x_max, nx, params.x_refinement,
        params.x_refinement_function, parameters_x, x_coords);
    params.cell_num_y = computeAxisNodeCoords(y_min, y_max, ny, params.y_refinement,
        params.y_refinement_function, parameters_y, y_coords);
    params.cell_num_z = computeAxisNodeCoords(z_min, z_max, nz, params.z_refinement,
        params.z_refinement_function, parameters_z, z_coords);

    nx = params.cell_num_x;
    ny = params.cell_num_y;
    nz = params.cell_num_z;

    const uint k_edge_count = (nx + 1) * (ny + 1) * nz;
    const uint j_edge_count = (nx + 1) * ny * (nz + 1);
    const uint k_face_count = nx * ny * (nz + 1);
    const uint j_face_count = nx * (ny + 1) * nz;

    auto nodeId = [ny, nz](uint i, uint j, uint k) -> uint {
        return (ny + 1) * (nz + 1) * i + (nz + 1) * j + k;
    };
    auto kEdgeId = [ny, nz](uint i, uint j, uint k) -> uint {
        return (ny + 1) * nz * i + nz * j + k;
    };
    auto jEdgeId = [k_edge_count, ny, nz](uint i, uint j, uint k) -> uint {
        return k_edge_count + (nz + 1) * ny * i + (nz + 1) * j + k;
    };
    auto iEdgeId = [k_edge_count, j_edge_count, ny, nz](uint i, uint j, uint k) -> uint {
        return k_edge_count + j_edge_count + (nz + 1) * (ny + 1) * i + (nz + 1) * j + k;
    };
    auto kFaceId = [ny, nz](uint i, uint j, uint k) -> uint {
        return ny * (nz + 1) * i + (nz + 1) * j + k;
    };
    auto jFaceId = [k_face_count, ny, nz](uint i, uint j, uint k) -> uint {
        return k_face_count + (ny + 1) * nz * i + nz * j + k;
    };
    auto iFaceId = [k_face_count, j_face_count, ny, nz](uint i, uint j, uint k) -> uint {
        return k_face_count + j_face_count + ny * nz * i + nz * j + k;
    };

    for (uint i = 0; i <= nx; ++i) {
        for (uint j = 0; j <= ny; ++j) {
            for (uint k = 0; k <= nz; ++k) {
                msh.push_node(nodeId(i, j, k), arrow(
                    x_coords[i],
                    y_coords[j],
                    z_coords[k]));
            }
        }
    }

    for (uint i = 0; i <= nx; ++i) {
        for (uint j = 0; j <= ny; ++j) {
            for (uint k = 0; k < nz; ++k) {
                msh.push_edge(kEdgeId(i, j, k), nodeId(i, j, k), nodeId(i, j, k + 1));
            }
        }
    }

    for (uint i = 0; i <= nx; ++i) {
        for (uint j = 0; j < ny; ++j) {
            for (uint k = 0; k <= nz; ++k) {
                msh.push_edge(jEdgeId(i, j, k), nodeId(i, j, k), nodeId(i, j + 1, k));
            }
        }
    }

    for (uint i = 0; i < nx; ++i) {
        for (uint j = 0; j <= ny; ++j) {
            for (uint k = 0; k <= nz; ++k) {
                msh.push_edge(iEdgeId(i, j, k), nodeId(i, j, k), nodeId(i + 1, j, k));
            }
        }
    }

    for (uint i = 0; i < nx; ++i) {
        for (uint j = 0; j < ny; ++j) {
            for (uint k = 0; k <= nz; ++k) {
                const uint face = kFaceId(i, j, k);
                msh.push_face(face);
                msh.add_face_edge_link(face, iEdgeId(i, j, k));
                msh.add_face_edge_link(face, iEdgeId(i, j + 1, k));
                msh.add_face_edge_link(face, jEdgeId(i, j, k));
                msh.add_face_edge_link(face, jEdgeId(i + 1, j, k));
            }
        }
    }

    for (uint i = 0; i < nx; ++i) {
        for (uint j = 0; j <= ny; ++j) {
            for (uint k = 0; k < nz; ++k) {
                const uint face = jFaceId(i, j, k);
                msh.push_face(face);
                msh.add_face_edge_link(face, iEdgeId(i, j, k));
                msh.add_face_edge_link(face, iEdgeId(i, j, k + 1));
                msh.add_face_edge_link(face, kEdgeId(i, j, k));
                msh.add_face_edge_link(face, kEdgeId(i + 1, j, k));
            }
        }
    }

    for (uint i = 0; i <= nx; ++i) {
        for (uint j = 0; j < ny; ++j) {
            for (uint k = 0; k < nz; ++k) {
                const uint face = iFaceId(i, j, k);
                msh.push_face(face);
                msh.add_face_edge_link(face, jEdgeId(i, j, k));
                msh.add_face_edge_link(face, jEdgeId(i, j, k + 1));
                msh.add_face_edge_link(face, kEdgeId(i, j, k));
                msh.add_face_edge_link(face, kEdgeId(i, j + 1, k));
            }
        }
    }

    for (uint i = 0; i < nx; ++i) {
        for (uint j = 0; j < ny; ++j) {
            for (uint k = 0; k < nz; ++k) {
                const uint cell = msh.cell_free();
                msh.push_cell(cell);
                msh.add_cell_face_link(cell, kFaceId(i, j, k));
                msh.add_cell_face_link(cell, kFaceId(i, j, k + 1));
                msh.add_cell_face_link(cell, jFaceId(i, j, k));
                msh.add_cell_face_link(cell, jFaceId(i, j + 1, k));
                msh.add_cell_face_link(cell, iFaceId(i, j, k));
                msh.add_cell_face_link(cell, iFaceId(i + 1, j, k));
            }
        }
    }
}

void assignSimpleMeshInBoxTypes(mesh& msh, const SimpleMeshInBoxParams& params,
    std::vector<uint>& msh_face_type, std::vector<uint>& msh_cell_type,
    std::vector<std::pair<uint, std::string>>& face_names)
{
    const uint nx = params.cell_num_x;
    const uint ny = params.cell_num_y;
    const uint nz = params.cell_num_z;

    const uint k_face_count = nx * ny * (nz + 1);
    const uint j_face_count = nx * (ny + 1) * nz;

    auto kFaceId = [ny, nz](uint i, uint j, uint k) -> uint {
        return ny * (nz + 1) * i + (nz + 1) * j + k;
    };
    auto jFaceId = [k_face_count, ny, nz](uint i, uint j, uint k) -> uint {
        return k_face_count + (ny + 1) * nz * i + nz * j + k;
    };
    auto iFaceId = [k_face_count, j_face_count, ny, nz](uint i, uint j, uint k) -> uint {
        return k_face_count + j_face_count + ny * nz * i + nz * j + k;
    };

    face_names.resize(SIMPLE_BOX_FACE_TYPE_COUNT);
    face_names[SIMPLE_BOX_FACE_X_MIN] = std::make_pair(SIMPLE_BOX_FACE_X_MIN, params.bound_x_min);
    face_names[SIMPLE_BOX_FACE_X_MAX] = std::make_pair(SIMPLE_BOX_FACE_X_MAX, params.bound_x_max);
    face_names[SIMPLE_BOX_FACE_Y_MIN] = std::make_pair(SIMPLE_BOX_FACE_Y_MIN, params.bound_y_min);
    face_names[SIMPLE_BOX_FACE_Y_MAX] = std::make_pair(SIMPLE_BOX_FACE_Y_MAX, params.bound_y_max);
    face_names[SIMPLE_BOX_FACE_Z_MIN] = std::make_pair(SIMPLE_BOX_FACE_Z_MIN, params.bound_z_min);
    face_names[SIMPLE_BOX_FACE_Z_MAX] = std::make_pair(SIMPLE_BOX_FACE_Z_MAX, params.bound_z_max);

    msh_face_type.assign(msh.faces_size(), unull);
    msh_cell_type.assign(msh.cells_size(), 0);

    for (uint i = 0; i < nx; ++i) {
        for (uint j = 0; j < ny; ++j) {
            msh_face_type[kFaceId(i, j, 0)] = SIMPLE_BOX_FACE_Z_MIN;
            msh_face_type[kFaceId(i, j, nz)] = SIMPLE_BOX_FACE_Z_MAX;
        }
    }

    for (uint i = 0; i < nx; ++i) {
        for (uint k = 0; k < nz; ++k) {
            msh_face_type[jFaceId(i, 0, k)] = SIMPLE_BOX_FACE_Y_MIN;
            msh_face_type[jFaceId(i, ny, k)] = SIMPLE_BOX_FACE_Y_MAX;
        }
    }

    for (uint j = 0; j < ny; ++j) {
        for (uint k = 0; k < nz; ++k) {
            msh_face_type[iFaceId(0, j, k)] = SIMPLE_BOX_FACE_X_MIN;
            msh_face_type[iFaceId(nx, j, k)] = SIMPLE_BOX_FACE_X_MAX;
        }
    }
}

int createSimpleMeshInBox(const std::string& path)
{
    const SimpleMeshInBoxProjectKey project_key = parseSimpleMeshInBoxProjectKey(path);

    SimpleMeshInBoxParams params;
    readSimpleMeshInBoxParams(project_key, params);
    validateProgressionParams(params);

    mesh msh;
    buildStructuredBoxMesh(msh, params); // Перенёс в начало, т.к. количество клеток может поменяться при расчёте meshа

    std::cout << "createSimpleMeshInBox: " << path << "\n";
    std::cout << "catalog: " << project_key.dir << "\n" << " project: " << project_key.project_name << "\n";
    std::cout << "box sizes: dx=" << params.dx << " dy=" << params.dy << " dz=" << params.dz << "\n";
    std::cout << "origin vertex: x=" << params.origin_x << " y=" << params.origin_y
        << " z=" << params.origin_z << "\n";
    std::cout << "cell nums: x=" << params.cell_num_x << " y=" << params.cell_num_y
        << " z=" << params.cell_num_z << "\n";
    std::cout << "block: " << params.block_name << "\n";
    std::cout << "bounds: x_max=" << params.bound_x_max << " x_min=" << params.bound_x_min
        << " y_max=" << params.bound_y_max << " y_min=" << params.bound_y_min
        << " z_max=" << params.bound_z_max << " z_min=" << params.bound_z_min << "\n";
    std::cout << "refinement functions:"
        << " x=" << refinementFunctionName(params.x_refinement_function)
        << " y=" << refinementFunctionName(params.y_refinement_function)
        << " z=" << refinementFunctionName(params.z_refinement_function) << "\n";
    std::cout << "refinement parameters: power_x=" << params.power_x
        << " power_y=" << params.power_y << " power_z=" << params.power_z << "\n";
    std::cout << "                       first_cell_width_x=" << params.first_cell_width_x
        << " first_cell_width_y=" << params.first_cell_width_y
        << " first_cell_width_z=" << params.first_cell_width_z << "\n";
    std::cout << "  x_refinement=" << axisRefinementName(params.x_refinement)
        << " y_refinement=" << axisRefinementName(params.y_refinement)
        << " z_refinement=" << axisRefinementName(params.z_refinement) << "\n";


    uint unlinked_faces = 0;
    for (uint fi = 0; fi < msh.faces().size(); ++fi) {
        const uint face = msh.faces(fi);
        if (msh.faces_cells(face).first == unull)
            ++unlinked_faces;
    }
    if (unlinked_faces > 0) {
        std::cout << "Error: " << unlinked_faces << " faces have no cell links.\n";
        std::exit(141);
    }

    uint cells_not_hex = 0;
    for (uint ci = 0; ci < msh.cells().size(); ++ci) {
        const uint cell = msh.cells(ci);
        const uint face_count = msh.cell_faces_size(cell);
        if (face_count != 6) {
            if (cells_not_hex < 10) {
                std::cout << "Error: cell " << cell << " has " << face_count << " faces (expected 6).\n";
            }
            ++cells_not_hex;
        }
    }
    if (cells_not_hex > 0) {
        std::cout << "Error: " << cells_not_hex << " cells do not have exactly 6 faces.\n";
        std::exit(141);
    }
    std::cout << "topology check: all cells have 6 faces.\n";

    std::vector<uint> msh_face_type;
    std::vector<uint> msh_cell_type;
    std::vector<std::pair<uint, std::string>> face_names;
    assignSimpleMeshInBoxTypes(msh, params, msh_face_type, msh_cell_type, face_names);

    uint boundary_faces = 0;
    for (uint fi = 0; fi < msh.faces().size(); ++fi) {
        const uint face = msh.faces(fi);
        if (msh_face_type[face] != unull)
            ++boundary_faces;
    }
    std::cout << "face types: " << boundary_faces << " boundary, "
        << (msh.faces().size() - boundary_faces) << " internal\n";
    for (uint type_index = 0; type_index < SIMPLE_BOX_FACE_TYPE_COUNT; ++type_index) {
        std::cout << "  type " << type_index << " (" << SIMPLE_BOX_FACE_TYPE_KEYS[type_index]
            << "): " << face_names[type_index].second << "\n";
    }
    std::cout << "cell type: all cells -> block 0 (" << params.block_name << ")\n";

    writeSimpleMeshInBoxBoundTypes(project_key, face_names);

    std::cout << "mesh nodes: " << msh.nodes_size()
        << " edges: " << msh.edges_size()
        << " faces: " << msh.faces_size()
        << " cells: " << msh.cells_size() << "\n";

    const std::string plt_path = simpleMeshInBoxPltPath(project_key);
    std::ofstream out(plt_path.c_str());
    if (!out) {
        std::cout << "\nCan't open " << plt_path << "\n";
        std::exit(141);
    }
    writePolyMesh(msh, out);
    std::cout << "written: " << plt_path << "\n";
    std::cout << "written: " << simpleMeshInBoxBoundTypesPath(project_key) << "\n";

    return 0;
}

} // namespace smbox
