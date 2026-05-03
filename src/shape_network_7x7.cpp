#include "shape_network_7x7.h"

ShapeNetwork7x7::ShapeNetwork7x7(float* image_data, String params_path)
    : NeuralNetworkBase(image_data, params_path, 3),
      conv1_weights(8 * 1 * 3 * 3, 0.0f),
      conv1_bias(8, 0.0f),
      conv2_weights(16 * 8 * 3 * 3, 0.0f),
      conv2_bias(16, 0.0f),
      fc1_weights(32 * 784, 0.0f),
      fc1_bias(32, 0.0f),
      fc2_weights(3 * 32, 0.0f),
      fc2_bias(3, 0.0f),
      input_tensor(7 * 7, 0.0f),
      conv1_output(8 * 7 * 7, 0.0f),
      conv2_output(16 * 7 * 7, 0.0f),
      fc1_output(32, 0.0f) {
    load_weights();
}

bool ShapeNetwork7x7::load_weights() {
    File file;
    if (!begin_weight_session(file)) {
        return false;
    }

    const bool ok =
        load_tensor(file, conv1_weights) &&
        load_tensor(file, conv1_bias) &&
        load_tensor(file, conv2_weights) &&
        load_tensor(file, conv2_bias) &&
        load_tensor(file, fc1_weights) &&
        load_tensor(file, fc1_bias) &&
        load_tensor(file, fc2_weights) &&
        load_tensor(file, fc2_bias);

    end_weight_session(file);

    if (ok) {
        Serial.printf("%s cnn weights loaded\n", model_name());
    }

    return ok;
}

void ShapeNetwork7x7::forward() {
    load_input(input_tensor);
    conv2d_same(input_tensor, 1, 7, 7, conv1_weights, conv1_bias, 8, conv1_output);
    relu_inplace(conv1_output);

    conv2d_same(conv1_output, 8, 7, 7, conv2_weights, conv2_bias, 16, conv2_output);
    relu_inplace(conv2_output);

    linear(conv2_output, fc1_weights, fc1_bias, 32, fc1_output);
    relu_inplace(fc1_output);

    linear(fc1_output, fc2_weights, fc2_bias, 3, outputs);
}

const char* ShapeNetwork7x7::model_name() const {
    return "shape_cnn_7x7";
}
