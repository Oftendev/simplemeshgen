#include "../mesh.h"
#include "../simple_mesh_in_box.h"


int main(int argc, const char** argv) {
	const std::string sw(argv[1]);
	smbox::createSimpleMeshInBox(sw);
	return 0;
}