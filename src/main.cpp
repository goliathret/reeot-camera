// Makes reeot_camera.pkz from the code of the mod

#include <cstdio>

#include "Resource/RZBinaryData.h"

using namespace PKChunkBuilders;

int main(int argc, char** argv) try {
  const std::string code = argv[1];

  PKPackage pak = PKPackage();
  pak.insert(PackageRoot(0, "reeot_camera", "reeot_pack"));

  Library(pak, Gen_BinaryDataLibrary)
      .insert(RZBinaryData::FromFile(code, "reeot_camera.wasm").Build());

  Link(pak);
  pak.WriteToFile(argv[2], true);
  return 0;
} catch (const std::exception& error) {
  std::puts(error.what());
  return 1;
}
