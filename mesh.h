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

    // Number of allocated nodes in node_alive_ vector
    uint node_free() const;
    // Number of allocated edges in edge_alive_ vector
    uint edge_free() const;
    // Number of allocated faces in face_alive_ vector
    uint face_free() const;
    // Number of allocated cells in cell_alive_ vector
    uint cell_free() const;

    // Add a node at position r with given index i
    bool push_node(uint i, const arrow& r);
    // Add an edge connecting nodes n0 and n1 with given index i
    bool push_edge(uint i, uint n0, uint n1);
    // Add a face with given index i
    bool push_face(uint i);
    // Add a cell with given index i
    bool push_cell(uint i);

    // Linking

    // Link node n to edge e (if edge is not full i.e. has enull or identical nodes)
    bool add_node_edge_link(uint n, uint e);
    // Add edge e to face f
    bool add_face_edge_link(uint f, uint e);
    // Add cell c to face f (if face is not full)
    bool add_cell_face_link(uint c, uint f);

    // Edge ordering

    // Sort face edges in cyclic order
    void sort_face_edges(uint f);
    // Sort edges for all faces
    void sort_all_faces_edges();
    
    // Number of allocated nodes in node_alive_ vector
    uint nodes_size() const { return static_cast<uint>(node_alive_.size()); }
    // Number of allocated edges in edge_alive_ vector
    uint edges_size() const { return static_cast<uint>(edge_alive_.size()); }
    // Number of allocated faces in face_alive_ vector
    uint faces_size() const { return static_cast<uint>(face_alive_.size()); }
    // Number of allocated cells in cell_alive_ vector
    uint cells_size() const { return static_cast<uint>(cell_alive_.size()); }

    
    const std::vector<uint>& nodes() const { return nodes_; }
    const std::vector<uint>& edges() const { return edges_; }
    const std::vector<uint>& faces() const { return faces_; }
    const std::vector<uint>& cells() const { return cells_; }

    uint nodes(uint i) const { return nodes_[i]; }
    uint edges(uint i) const { return edges_[i]; }
    uint faces(uint i) const { return faces_[i]; }
    uint cells(uint i) const { return cells_[i]; }


    // Arrow coordinates of node i
    const arrow& radn(uint i) const { return radn_[i]; }

    // Node pairs (node1, node2) connected by edge i
    const std::pair<uint, uint>& edges_nodes(uint i) const { return edges_nodes_[i]; }

    // Cell pairs (cell1, cell2) adjacent to face i (left, right)
    const std::pair<uint, uint>& faces_cells(uint i) const { return faces_cells_[i]; }

    // Flat storage manipulators

    // Range [first, second) into face_edges() flat storage (like rt::mesh::mesh).

    //  Get range of indexes [first, second) into the flat face_edges_ storage (indexes of edges of i face)
    const std::pair<uint, uint>& faces_edges(uint i) const;
    // Get edge ID at given flat storage slot [f1_edge1, ..., f1_edgeM, f2_edge1, ... f2_edgeL, ...]
    uint face_edges(uint slot) const;

    // Get range of indexes [first, second) into the flat cell_faces_ storage (indexes of faces of i cell)  
    const std::pair<uint, uint>& cells_faces(uint i) const;
    // Get face ID at given flat storage slot [с1_face1, ..., с1_faceM, с2_face1, ... с2_faceL, ...]
    uint cell_faces(uint slot) const;
    // Number of faces belonging to cell c
    uint cell_faces_size(uint c) const;

    // Get range of indexes [first, second) into the flat edge_faces_ storage (indexes of faces connected to i edge)  
    const std::pair<uint, uint>& edges_faces(uint i) const;
    // Get face ID at given flat storage slot [e1_face1, ..., e1_faceM, e2_face1, ... e2_faceL, ...]
    uint edge_faces(uint slot) const;

    // Get range of indexes [first, second) into the flat node_edges_ storage (indexes of edges connected to i node)
    const std::pair<uint, uint>& nodes_edges(uint i) const;
    // Get edge ID at given flat storage slot [n1_edge1, ..., n1_edgeM, n2_edge1, ... n2_edgeL, ...]
    uint node_edges(uint slot) const;


    // Get ordered cyclic node IDs for a face. Used for Tecplot FEPOLYHEDRON export.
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

    // Active element flags

    std::vector<char> node_alive_;
    std::vector<char> edge_alive_;
    std::vector<char> face_alive_;
    std::vector<char> cell_alive_;

    // Active element lists

    std::vector<uint> nodes_;
    std::vector<uint> edges_;
    std::vector<uint> faces_;
    std::vector<uint> cells_;

    std::vector<arrow> radn_; // Node coordinates
    std::vector<std::pair<uint, uint>> edges_nodes_; // List of edge endpoints
    std::vector<std::pair<uint, uint>> faces_cells_; // List of adjecent cells to each face

    // Adjacency lists 

    std::vector<std::vector<uint>> face_edges_;
    std::vector<std::vector<uint>> edge_faces_;
    std::vector<std::vector<uint>> cell_faces_;
    std::vector<std::vector<uint>> node_edges_;

    // Flat storage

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

// Export mesh to Tecplot FEPOLYHEDRON format
void writePolyMesh(mesh& msh, std::ostream& out);

} // namespace smbox
