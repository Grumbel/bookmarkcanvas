#pragma once

// How the full-page screenshot is displayed inside a bookmark card's frame.
enum class CropMode {
    Crop4x3,   // center-cropped to a 4:3 rectangle
    FullPage   // entire captured page, letterboxed to fit the frame
};
