#include "mesh.h"

#include <algorithm>
#include <iostream>
#include <set>

namespace smbox {

namespace {

arrow cross(const arrow& a, const arrow& b)
{
    return arrow(
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0]);
}

double dot(const arrow& a, const arrow& b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

arrow sub(const arrow& a, const arrow& b)
{
    return arrow(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
}

arrow add(const arrow& a, const arrow& b)
{
    return arrow(a[0] + b[0], a[1] + b[1], a[2] + b[2]);
}

arrow mul(const arrow& a, double s)
{
    return arrow(a[0] * s, a[1] * s, a[2] * s);
}

// Same node extraction as rt::mesh_generator_tools::writePolyMesh:
// for each edge, emit the node shared with the next edge (cyclic).
void face_nodes_from_sorted_edges(const mesh& msh, uint facei, std::vector<uint>& out)
{
    out.clear();
    const auto& fe = msh.faces_edges(facei);
    for (uint j = fe.first; j < fe.second; ++j) {
        const uint edgej = msh.face_edges(j);
        const uint edgej_ = (j + 1 < fe.second)
            ? msh.face_edges(j + 1)
            : msh.face_edges(fe.first);
        const uint n0 = msh.edges_nodes(edgej).first;
        const uint n1 = msh.edges_nodes(edgej).second;
        const uint n0_ = msh.edges_nodes(edgej_).first;
        const uint n1_ = msh.edges_nodes(edgej_).second;
        uint n_ = unull;
        if (n0_ == n0 || n0_ == n1)
            n_ = n0_;
        else
            n_ = n1_;
        if (n_ == unull) {
            std::cout << "error edges = " << edgej << ", " << edgej_ << "\n";
            std::cout << "nodes : " << n0 << " " << n1 << "; " << n0_ << " " << n1_ << "\n";
        }
        out.push_back(n_);
    }
}

// Tecplot FEPOLYHEDRON: right-hand rule on face nodes must point to the RIGHT element.
// Boundary faces use right=0, so the normal must point away from the only (left) cell.
void orient_face_nodes_for_tecplot(const mesh& msh, uint facei,
    const std::vector<arrow>& cell_centers, std::vector<uint>& nodes)
{
    if (nodes.size() < 3)
        return;

    arrow nrm;
    for (uint i = 0; i < nodes.size(); ++i) {
        nrm = add(nrm, cross(msh.radn(nodes[i]), msh.radn(nodes[(i + 1) % nodes.size()])));
    }

    arrow face_center;
    for (uint n : nodes)
        face_center = add(face_center, msh.radn(n));
    face_center = mul(face_center, 1.0 / static_cast<double>(nodes.size()));

    const auto& lc = msh.faces_cells(facei);
    const uint left = lc.first;
    const uint right = lc.second;

    bool reverse = false;
    if (left == unull)
        return;

    if (left == right || right == unull) {
        // Boundary in .plt: left=cell, right=0. Normal must point outward (away from left).
        if (dot(nrm, sub(cell_centers[left], face_center)) > 0.0)
            reverse = true;
    }
    else {
        // Internal: normal must point toward the right cell.
        if (dot(nrm, sub(cell_centers[right], face_center)) < 0.0)
            reverse = true;
    }

    if (reverse)
        std::reverse(nodes.begin(), nodes.end());
}

std::vector<arrow> compute_cell_centers(const mesh& msh)
{
    std::vector<arrow> centers(msh.cells_size());
    std::vector<uint> face_nodes;
    for (uint ci = 0; ci < msh.cells().size(); ++ci) {
        const uint c = msh.cells(ci);
        std::set<uint> node_ids;
        const auto& cf = msh.cells_faces(c);
        for (uint i = cf.first; i < cf.second; ++i) {
            face_nodes_from_sorted_edges(msh, msh.cell_faces(i), face_nodes);
            for (uint n : face_nodes)
                node_ids.insert(n);
        }
        arrow sum;
        for (uint n : node_ids)
            sum = add(sum, msh.radn(n));
        if (!node_ids.empty())
            centers[c] = mul(sum, 1.0 / static_cast<double>(node_ids.size()));
    }
    return centers;
}

} // namespace

bool mesh::add_pair_link(std::pair<uint, uint>& s, uint w)
{
    if (s.first == unull) {
        if (s.second != unull) {
            s.first = w;
            return true;
        }
        s.first = s.second = w;
        return true;
    }
    if (s.second == unull) {
        s.second = w;
        return true;
    }
    if (s.first == s.second) {
        s.second = w;
        return true;
    }
    return false;
}

bool mesh::test_pair_link(const std::pair<uint, uint>& s, uint w)
{
    return s.first == w || s.second == w;
}

void mesh::ensure_node_storage(uint i)
{
    if (i >= node_alive_.size()) {
        node_alive_.resize(i + 1, 0);
        radn_.resize(i + 1);
        node_edges_.resize(i + 1);
        node_edges_dirty_ = true;
    }
}

void mesh::ensure_edge_storage(uint i)
{
    if (i >= edge_alive_.size()) {
        edge_alive_.resize(i + 1, 0);
        edges_nodes_.resize(i + 1, std::make_pair(unull, unull));
        edge_faces_.resize(i + 1);
        edge_faces_dirty_ = true;
    }
}

void mesh::ensure_face_storage(uint i)
{
    if (i >= face_alive_.size()) {
        face_alive_.resize(i + 1, 0);
        faces_cells_.resize(i + 1, std::make_pair(unull, unull));
        face_edges_.resize(i + 1);
        face_edges_dirty_ = true;
    }
}

void mesh::ensure_cell_storage(uint i)
{
    if (i >= cell_alive_.size()) {
        cell_alive_.resize(i + 1, 0);
        cell_faces_.resize(i + 1);
        cell_faces_dirty_ = true;
    }
}

uint mesh::node_free() const
{
    return static_cast<uint>(node_alive_.size());
}

uint mesh::edge_free() const
{
    return static_cast<uint>(edge_alive_.size());
}

uint mesh::face_free() const
{
    return static_cast<uint>(face_alive_.size());
}

uint mesh::cell_free() const
{
    return static_cast<uint>(cell_alive_.size());
}

bool mesh::push_node(uint i, const arrow& r)
{
    ensure_node_storage(i);
    if (node_alive_[i])
        return false;
    node_alive_[i] = 1;
    radn_[i] = r;
    nodes_.push_back(i);
    return true;
}

bool mesh::push_edge(uint i, uint n0, uint n1)
{
    ensure_edge_storage(i);
    if (edge_alive_[i])
        return false;

    if (n0 == unull) {
        if (n1 != unull)
            n0 = n1;
    }
    else if (n1 == unull) {
        if (n0 != unull)
            n1 = n0;
    }

    edge_alive_[i] = 1;
    edges_.push_back(i);

    if (n0 != unull) {
        add_node_edge_link(n0, i);
    }
    if (n1 != n0 && n1 != unull) {
        add_node_edge_link(n1, i);
    }
    return true;
}

bool mesh::push_face(uint i)
{
    ensure_face_storage(i);
    if (face_alive_[i])
        return false;
    face_alive_[i] = 1;
    faces_cells_[i] = std::make_pair(unull, unull);
    faces_.push_back(i);
    return true;
}

bool mesh::push_cell(uint i)
{
    ensure_cell_storage(i);
    if (cell_alive_[i])
        return false;
    cell_alive_[i] = 1;
    cells_.push_back(i);
    return true;
}

bool mesh::add_node_edge_link(uint n, uint e)
{
    ensure_node_storage(n);
    ensure_edge_storage(e);
    if (test_pair_link(edges_nodes_[e], n))
        return false;
    if (!add_pair_link(edges_nodes_[e], n))
        return false;
    node_edges_[n].push_back(e);
    node_edges_dirty_ = true;
    return true;
}

bool mesh::add_face_edge_link(uint f, uint e)
{
    ensure_face_storage(f);
    ensure_edge_storage(e);
    auto& fe = face_edges_[f];
    if (std::find(fe.begin(), fe.end(), e) != fe.end())
        return false;
    fe.push_back(e);
    edge_faces_[e].push_back(f);
    face_edges_dirty_ = true;
    edge_faces_dirty_ = true;
    return true;
}

bool mesh::add_cell_face_link(uint c, uint f)
{
    ensure_cell_storage(c);
    ensure_face_storage(f);
    if (test_pair_link(faces_cells_[f], c))
        return false;
    if (!add_pair_link(faces_cells_[f], c))
        return false;
    cell_faces_[c].push_back(f);
    cell_faces_dirty_ = true;
    return true;
}

void mesh::sort_face_edges(uint f)
{
    if (f >= face_edges_.size())
        return;

    auto& fe = face_edges_[f];
    if (fe.size() <= 1)
        return;

    std::vector<char> rev(fe.size(), 0);
    for (uint i = 0, im = static_cast<uint>(fe.size() - 1); i != im; ++i) {
        const uint e = fe[i];
        const auto& en = edges_nodes_[e];
        const uint n = rev[i] ? en.first : en.second;
        for (uint j = i + 1, jm = static_cast<uint>(fe.size()); j != jm; ++j) {
            const auto& een = edges_nodes_[fe[j]];
            if (een.first == n) {
                rev[j] = 0;
                std::swap(fe[i + 1], fe[j]);
                std::swap(rev[i + 1], rev[j]);
                rev[i + 1] = 0;
                break;
            }
            if (een.second == n) {
                rev[j] = 1;
                std::swap(fe[i + 1], fe[j]);
                std::swap(rev[i + 1], rev[j]);
                rev[i + 1] = 1;
                break;
            }
        }
    }
    face_edges_dirty_ = true;
}

void mesh::sort_all_faces_edges()
{
    for (uint fi = 0; fi < faces_.size(); ++fi)
        sort_face_edges(faces_[fi]);
}

void mesh::rebuild_face_edges_flat() const
{
    if (!face_edges_dirty_)
        return;

    face_edges_flat_.clear();
    faces_edges_range_.assign(face_edges_.size(), std::make_pair(unull, unull));
    for (uint f : faces_) {
        const uint first = static_cast<uint>(face_edges_flat_.size());
        for (uint e : face_edges_[f])
            face_edges_flat_.push_back(e);
        faces_edges_range_[f] = std::make_pair(first, static_cast<uint>(face_edges_flat_.size()));
    }
    face_edges_dirty_ = false;
}

void mesh::rebuild_cell_faces_flat() const
{
    if (!cell_faces_dirty_)
        return;

    cell_faces_flat_.clear();
    cells_faces_range_.assign(cell_faces_.size(), std::make_pair(unull, unull));
    for (uint c : cells_) {
        const uint first = static_cast<uint>(cell_faces_flat_.size());
        for (uint f : cell_faces_[c])
            cell_faces_flat_.push_back(f);
        cells_faces_range_[c] = std::make_pair(first, static_cast<uint>(cell_faces_flat_.size()));
    }
    cell_faces_dirty_ = false;
}

void mesh::rebuild_edge_faces_flat() const
{
    if (!edge_faces_dirty_)
        return;

    edge_faces_flat_.clear();
    edges_faces_range_.assign(edge_faces_.size(), std::make_pair(unull, unull));
    for (uint e : edges_) {
        const uint first = static_cast<uint>(edge_faces_flat_.size());
        for (uint f : edge_faces_[e])
            edge_faces_flat_.push_back(f);
        edges_faces_range_[e] = std::make_pair(first, static_cast<uint>(edge_faces_flat_.size()));
    }
    edge_faces_dirty_ = false;
}

void mesh::rebuild_node_edges_flat() const
{
    if (!node_edges_dirty_)
        return;

    node_edges_flat_.clear();
    nodes_edges_range_.assign(node_edges_.size(), std::make_pair(unull, unull));
    for (uint n : nodes_) {
        const uint first = static_cast<uint>(node_edges_flat_.size());
        for (uint e : node_edges_[n])
            node_edges_flat_.push_back(e);
        nodes_edges_range_[n] = std::make_pair(first, static_cast<uint>(node_edges_flat_.size()));
    }
    node_edges_dirty_ = false;
}

const std::pair<uint, uint>& mesh::faces_edges(uint i) const
{
    rebuild_face_edges_flat();
    return faces_edges_range_[i];
}

uint mesh::face_edges(uint slot) const
{
    rebuild_face_edges_flat();
    return face_edges_flat_[slot];
}

const std::pair<uint, uint>& mesh::cells_faces(uint i) const
{
    rebuild_cell_faces_flat();
    return cells_faces_range_[i];
}

uint mesh::cell_faces(uint slot) const
{
    rebuild_cell_faces_flat();
    return cell_faces_flat_[slot];
}

uint mesh::cell_faces_size(uint c) const
{
    if (c >= cell_faces_.size())
        return 0;
    return static_cast<uint>(cell_faces_[c].size());
}

const std::pair<uint, uint>& mesh::edges_faces(uint i) const
{
    rebuild_edge_faces_flat();
    return edges_faces_range_[i];
}

uint mesh::edge_faces(uint slot) const
{
    rebuild_edge_faces_flat();
    return edge_faces_flat_[slot];
}

const std::pair<uint, uint>& mesh::nodes_edges(uint i) const
{
    rebuild_node_edges_flat();
    return nodes_edges_range_[i];
}

uint mesh::node_edges(uint slot) const
{
    rebuild_node_edges_flat();
    return node_edges_flat_[slot];
}

void mesh::face_ordered_nodes(uint f, std::vector<uint>& out) const
{
    // Match rt::mesh_generator_tools::writePolyMesh node extraction.
    face_nodes_from_sorted_edges(*this, f, out);
}

void writePolyMesh(mesh& msh, std::ostream& out)
{
    msh.sort_all_faces_edges();

    std::vector<uint> nodes(msh.nodes_size(), unull);
    std::vector<uint> cells(msh.cells_size(), unull);

    uint n = 0;
    for (uint i = 0; i < msh.nodes().size(); ++i) {
        const uint nodei = msh.nodes(i);
        ++n;
        nodes[nodei] = n;
    }
    uint c = 0;
    for (uint i = 0; i < msh.cells().size(); ++i) {
        const uint celli = msh.cells(i);
        ++c;
        cells[celli] = c;
    }

    uint total_num_face_nodes = 0;
    for (uint facei_x = 0; facei_x < msh.faces().size(); ++facei_x) {
        const uint facei = msh.faces(facei_x);
        const auto& fe = msh.faces_edges(facei);
        total_num_face_nodes += fe.second - fe.first;
    }

    const std::vector<arrow> cell_centers = compute_cell_centers(msh);

    std::vector<std::vector<uint>> face_nodes(msh.faces_size());
    for (uint facei_x = 0; facei_x < msh.faces().size(); ++facei_x) {
        const uint facei = msh.faces(facei_x);
        face_nodes_from_sorted_edges(msh, facei, face_nodes[facei]);
        orient_face_nodes_for_tecplot(msh, facei, cell_centers, face_nodes[facei]);
    }

    out << "variables=x,y,z\nzone\nzonetype=FEPOLYHEDRON\n";
    out << "nodes=" << msh.nodes().size();
    out << "\nfaces=" << msh.faces().size() << "\nelements=" << msh.cells().size() << "\n";
    out << "totalNumFaceNodes=" << total_num_face_nodes
        << "\nNumConnectedBoundaryFaces=0\nTotalNumBoundaryConnections=0\n";

    for (uint i_x = 0; i_x < msh.nodes().size(); ++i_x) {
        const uint i = msh.nodes(i_x);
        out << msh.radn(i)[0] << "\n";
    }
    out << "\n";
    for (uint i_x = 0; i_x < msh.nodes().size(); ++i_x) {
        const uint i = msh.nodes(i_x);
        out << msh.radn(i)[1] << "\n";
    }
    out << "\n";
    for (uint i_x = 0; i_x < msh.nodes().size(); ++i_x) {
        const uint i = msh.nodes(i_x);
        out << msh.radn(i)[2] << "\n";
    }
    out << "\n";
    out << "\n";

    for (uint facei_x = 0; facei_x < msh.faces().size(); ++facei_x) {
        const uint facei = msh.faces(facei_x);
        out << face_nodes[facei].size() << "\n";
    }
    out << "\n";

    for (uint facei_x = 0; facei_x < msh.faces().size(); ++facei_x) {
        const uint facei = msh.faces(facei_x);
        for (uint node_id : face_nodes[facei])
            out << nodes[node_id] << "\n";
    }
    out << "\n";

    for (uint facei_x = 0; facei_x < msh.faces().size(); ++facei_x) {
        const uint facei = msh.faces(facei_x);
        if (msh.faces_cells(facei).first == unull) {
            std::cout << "facei = " << facei
                << " first = " << msh.faces_cells(facei).first
                << ", second = " << msh.faces_cells(facei).second << "\n";
        }
        out << cells[msh.faces_cells(facei).first] << "\n";
    }
    out << "\n\n";

    for (uint facei_x = 0; facei_x < msh.faces().size(); ++facei_x) {
        const uint facei = msh.faces(facei_x);
        const uint lci = msh.faces_cells(facei).first;
        const uint rci = msh.faces_cells(facei).second;
        if (rci == lci)
            out << 0 << "\n";
        else
            out << cells[rci] << "\n";
    }
}

} // namespace smbox
