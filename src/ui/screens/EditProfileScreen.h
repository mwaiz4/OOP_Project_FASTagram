#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"
#include "ui/widgets/Toggle.h"

#include <string>
#include <vector>

// The edit form (A4, A5, A6). Every change goes through the account's own
// validated setters, so it shows everywhere the account appears. Delete
// account removes everything the account owns after a confirmation.
class EditProfileScreen : public Screen {
public:
    EditProfileScreen(AppContext& ctx, ScreenManager& screens);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    void save();
    void delete_account();
    void import_avatar(const std::string& path);

    TextBox name_;
    TextBox bio_;
    Toggle private_;
    Button save_;
    Button delete_;
    ScrollView scroll_;
    std::string avatar_;
    std::vector<std::string> choices_;
    std::vector<Rectangle> choice_rects_;
    float private_y_;
    float avatars_y_;
};
