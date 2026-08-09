#pragma once

#include "mesh.h"

#include <string>
#include <utility>
#include <vector>

namespace smbox {

// Indices in msh_face_type for external box faces (see face_names table).
enum SimpleBoxFaceType : uint {
    SIMPLE_BOX_FACE_X_MIN = 0,
    SIMPLE_BOX_FACE_X_MAX = 1,
    SIMPLE_BOX_FACE_Y_MIN = 2,
    SIMPLE_BOX_FACE_Y_MAX = 3,
    SIMPLE_BOX_FACE_Z_MIN = 4,
    SIMPLE_BOX_FACE_Z_MAX = 5,
    SIMPLE_BOX_FACE_TYPE_COUNT = 6
};

enum SimpleMeshAxisRefinement : uint {
    SIMPLE_MESH_AXIS_REFINEMENT_NONE = 0,
    SIMPLE_MESH_AXIS_REFINEMENT_MIN = 1,
    SIMPLE_MESH_AXIS_REFINEMENT_MAX = 2,
    SIMPLE_MESH_AXIS_REFINEMENT_SYMMETRIC = 3
};

enum SimpleMeshRefinementFunction : uint {
    SIMPLE_MESH_REFINEMENT_FUNCTION_POWER_LAW = 0,
    SIMPLE_MESH_REFINEMENT_FUNCTION_TANGENT_HYPERBOLIC = 1,
    SIMPLE_MESH_REFINEMENT_FUNCTION_PROGRESSION = 2
};

// path = "<catalog_dir>/<project_name>", e.g. D:\...\simpe_gen_box\simple_mesh_in_box
struct SimpleMeshInBoxProjectKey {
    std::string dir;           // catalog directory (parent path)
    std::string project_name;  // last path segment (file name prefix)
};

struct SimpleMeshInBoxParams {
    double dx = 0.0;
    double dy = 0.0;
    double dz = 0.0;

    double origin_x = 0.0;
    double origin_y = 0.0;
    double origin_z = 0.0;

    uint cell_num_x = unull;
    uint cell_num_y = unull;
    uint cell_num_z = unull;

    std::string block_name;

    std::string bound_x_max;
    std::string bound_x_min;
    std::string bound_y_max;
    std::string bound_y_min;
    std::string bound_z_max;
    std::string bound_z_min;

    SimpleMeshRefinementFunction x_refinement_function = SIMPLE_MESH_REFINEMENT_FUNCTION_POWER_LAW;
    SimpleMeshRefinementFunction y_refinement_function = SIMPLE_MESH_REFINEMENT_FUNCTION_POWER_LAW;
    SimpleMeshRefinementFunction z_refinement_function = SIMPLE_MESH_REFINEMENT_FUNCTION_POWER_LAW;
    double power_x = 1.0;
    double power_y = 1.0;
    double power_z = 1.0;
    double first_cell_width_x = 0.0;
    double first_cell_width_y = 0.0;
    double first_cell_width_z = 0.0;
    SimpleMeshAxisRefinement x_refinement = SIMPLE_MESH_AXIS_REFINEMENT_NONE;
    SimpleMeshAxisRefinement y_refinement = SIMPLE_MESH_AXIS_REFINEMENT_NONE;
    SimpleMeshAxisRefinement z_refinement = SIMPLE_MESH_AXIS_REFINEMENT_NONE;
};

void readSimpleMeshInBoxParams(const SimpleMeshInBoxProjectKey& project_key, SimpleMeshInBoxParams& params);

void assignSimpleMeshInBoxTypes(mesh& msh, const SimpleMeshInBoxParams& params,
    std::vector<uint>& msh_face_type, std::vector<uint>& msh_cell_type,
    std::vector<std::pair<uint, std::string>>& face_names);

double refinementCoordinate(double normalized_coord,
    SimpleMeshRefinementFunction function, double length, uint segment_cell_count, const std::vector<double>& parameters);

uint computeAxisNodeCoords(double coord_min, double coord_max, uint cell_count,
    SimpleMeshAxisRefinement refinement, SimpleMeshRefinementFunction function,
    const std::vector<double>& parameters, std::vector<double>& coords);

void buildStructuredBoxMesh(mesh& msh, SimpleMeshInBoxParams& params);

int createSimpleMeshInBox(const std::string& path);

} // namespace smbox
