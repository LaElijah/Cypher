#ifndef GUI_CHILD_COMPONENT_H
#define GUI_CHILD_COMPONENT_H
#include <filesystem>
#include <iostream>
#include <memory>
#include <vector>

namespace Graphics {

class GUIChildComponent {
 public:
  GUIChildComponent(std::string name);
  virtual void draw() = 0;

 protected:
  std::string Name;
};

class ModelView : public GUIChildComponent {
 public:
  ModelView(
      std::shared_ptr<std::vector<std::filesystem::directory_entry>> files)
      // ModelView()
      : GUIChildComponent("##ModelView" + childCount), files(files) {
    ++childCount;
  }
  void draw() override;

 private:
  enum IconType { LINE, SMALL, MEDIUM, LARGE };
  std::shared_ptr<std::vector<std::filesystem::directory_entry>> files;
  static std::vector<IconType> IconTypes;
  IconType IconSetting = MEDIUM;
  static int childCount;
};
}  // namespace Graphics

#endif