// GUI editor eylem bildirimleri (main.cpp / gui_panels.cpp / gui_dialogs.cpp ortak)
#pragma once
#include "app_state.h"

namespace ckapp {
void openSceneFile(const std::string& relPath);
void saveSceneFile();
void refreshTree();
void openCodeTab(const std::string& rel);
void saveCodeTab(int idx);
void runCheck();
void startPlay();
void stopPlay();
void actionNewProject(AppState& A);
void actionMainMenu(AppState& A);
void openProjectFinish(AppState& A);          // acilis sonrasi: imlec+tree+sahne+son projeler+editor ekrani
void openDialogTab(const std::string& rel);   // diyalog dosyasini alt sekmede acar
void saveDialogTab(AppState& A);
void addEntityQuick(AppState& A, const std::string& type, const std::string& kind = "");
void applyProjectCursor(AppState& A);
void actionOpenProject(AppState& A, const std::string& dir);
void actionSaveAll(AppState& A);
void actionImportFile(AppState& A, const std::string& src);
void actionNewFolder(AppState& A, const std::string& name);
void actionNewFile(AppState& A, const std::string& name);
void actionDeleteSelected(AppState& A);
void actionNewScene(AppState& A, const std::string& name);
void actionRunBuild(AppState& A);
void sceneDirtyFix(AppState& A);
bool listActivated(bool changed, int idx);
extern bool g_comboOpen[8];
} // namespace ckapp
