#include "Renderer.h"

#include <vector>

int main()
{
    InitRenderer(
        800,
        600,
        "Matrix Engine Test");

    Matrix logo;
    Matrix icon;

    logo.LoadImage("logo.png");

    logo.Translate(-0.5f, 0.0f);
    logo.Rotate(15.0f);

    logo.Scale(0.5f, 0.5f);

    logo.SetColor(
        1.0f,
        1.0f,
        1.0f);

    icon.LoadImage("icon.png");

    // icon.Scale(0.5f, 0.5f);

    icon.Translate(
        0.5f,
        0.0f);

    icon.SetColor(
        0.5f,
        1.0f,
        0.5f);

    // icon.Crop(
    //     -0.5f,
    //     -0.5f,
    //     0.5f,
    //     0.5f);

    

    while (WindowOpen())
    {
        logo.Rotate(1.0f);
        icon.Rotate(-1.0f);
        std::vector<Matrix*> scene =
    {
        &logo,
        &icon
    };
        Display(scene);
    }

    Shutdown();

    return 0;
}
