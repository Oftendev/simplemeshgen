#pragma once

#include <ostream>
#include <utility>
#include <vector>

namespace smbox {

using uint = unsigned int;
constexpr uint unull = static_cast<uint>(-1);

// Minimal 3D point/vector (replacement for rt::math::arrow).
struct arrow {
    double v[3];

    arrow() : v{ 0.0, 0.0, 0.0 } {}
    arrow(double x, double y, double z) : v{ x, y, z } {}

    double operator[](int i) const { return v[i]; }
    double& operator[](int i) { return v[i]; }
};

// Lightweight mesh: only topology creation/linking and access needed to build
// a structured box mesh and write Tecplot FEPOLYHEDRON (.plt).
// No activate_geom, no solver structures.
class mesh {
public:
    mesh() = default;

    uint node_free() const;
    uint edge_free() const;
    uint face_free() const;
    uint cell_free() const;

    bool push_node(uint i, const arrow& r);
    bool push_edge(uint i, uint n0, uint n1);
    bool push_face(uint i);
    bool push_cell(uint i);

    bool add_node_edge_link(uint n, uint e);
    bool add_face_edge_link(uint f, uint e);
    bool add_cell_face_link(uint c, uint f);

    void sort_face_edges(uint f);
    void sort_all_faces_edges();

    uint nodes_size() const { return static_cast<uint>(node_alive_.size()); }
    uint edges_size() const { return static_cast<uint>(edge_alive_.size()); }
    uint faces_size() const { return static_cast<uint>(face_alive_.size()); }
    uint cells_size() const { return static_cast<uint>(cell_alive_.size()); }

    const std::vector<uint>& nodes() const { return nodes_; }
    const std::vector<uint>& edges() const { return edges_; }
    const std::vector<uint>& faces() const { return faces_; }
    const std::vector<uint>& cells() const { return cells_; }

    uint nodes(uint i) const { return nodes_[i]; }
    uint edges(uint i) const { return edges_[i]; }
    uint faces(uint i) const { return faces_[i]; }
    uint cells(uint i) const { return cells_[i]; }

    const arrow& radn(uint i) const { return radn_[i]; }
    const std::pair<uint, uint>& edges_nodes(uint i) const { return edges_nodes_[i]; }
    const std::pair<uint, uint>& faces_cells(uint i) const { return faces_cells_[i]; }

    // Range [first, second) into face_edges() flat storage (like rt::mesh::mesh).
    const std::pair<uint, uint>& faces_edges(uint i) const;
    uint face_edges(uint slot) const;

    const std::pair<uint, uint>& cells_faces(uint i) const;
    uint cell_faces(uint slot) const;
    uint cell_faces_size(uint c) const;

    const std::pair<uint, uint>& edges_faces(uint i) const;
    uint edge_faces(uint slot) const;

    const std::pair<uint, uint>& nodes_edges(uint i) const;
    uint node_edges(uint slot) const;

    // Ordered cyclic node ids of a face (for .plt export).
    void face_ordered_nodes(uint f, std::vector<uint>& out) const;

private:
    static bool add_pair_link(std::pair<uint, uint>& s, uint w);
    static bool test_pair_link(const std::pair<uint, uint>& s, uint w);

    void ensure_node_storage(uint i);
    void ensure_edge_storage(uint i);
    void ensure_face_storage(uint i);
    void ensure_cell_storage(uint i);

    void rebuild_face_edges_flat() const;
    void rebuild_cell_faces_flat() const;
    void rebuild_edge_faces_flat() const;
    void rebuild_node_edges_flat() const;

    std::vector<char> node_alive_;
    std::vector<char> edge_alive_;
    std::vector<char> face_alive_;
    std::vector<char> cell_alive_;

    std::vector<uint> nodes_;
    std::vector<uint> edges_;
    std::vector<uint> faces_;
    std::vector<uint> cells_;

    std::vector<arrow> radn_;
    std::vector<std::pair<uint, uint>> edges_nodes_;
    std::vector<std::pair<uint, uint>> faces_cells_;

    std::vector<std::vector<uint>> face_edges_;
    std::vector<std::vector<uint>> edge_faces_;
    std::vector<std::vector<uint>> cell_faces_;
    std::vector<std::vector<uint>> node_edges_;

    mutable bool face_edges_dirty_ = true;
    mutable bool cell_faces_dirty_ = true;
    mutable bool edge_faces_dirty_ = true;
    mutable bool node_edges_dirty_ = true;

    mutable std::vector<uint> face_edges_flat_;
    mutable std::vector<std::pair<uint, uint>> faces_edges_range_;
    mutable std::vector<uint> cell_faces_flat_;
    mutable std::vector<std::pair<uint, uint>> cells_faces_range_;
    mutable std::vector<uint> edge_faces_flat_;
    mutable std::vector<std::pair<uint, uint>> edges_faces_range_;
    mutable std::vector<uint> node_edges_flat_;
    mutable std::vector<std::pair<uint, uint>> nodes_edges_range_;
};

void writePolyMesh(mesh& msh, std::ostream& out);

} // namespace smbox
