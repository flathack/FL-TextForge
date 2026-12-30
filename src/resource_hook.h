// Serves the texts through the resource functions the game itself calls.
#pragma once

#include <string>
#include <vector>

#include "text_file.h"

namespace resource_hook
{
// resourceDlls: result of ParseResourceDlls. Returns false if the host program does not import
// the functions; nothing is changed then.
bool Install(Texts texts, std::vector<std::string> resourceDlls);
void Uninstall();
}
