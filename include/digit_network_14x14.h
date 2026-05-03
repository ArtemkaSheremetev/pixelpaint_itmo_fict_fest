#pragma once

#include "neural_network_base.h"

class DigitNetwork14x14 : public NeuralNetworkBase {
public:
    DigitNetwork14x14(float* image_data, String params_path);
    bool load_weights() override;
    void forward() override;

protected:
    const char* model_name() const override;

private:
    std::vector<float> conv1_weights;
    std::vector<float> conv1_bias;
    std::vector<float> conv2_weights;
    std::vector<float> conv2_bias;
    std::vector<float> fc1_weights;
    std::vector<float> fc1_bias;
    std::vector<float> fc2_weights;
    std::vector<float> fc2_bias;

    std::vector<float> input_tensor;
    std::vector<float> conv1_output;
    std::vector<float> pooled_output;
    std::vector<float> conv2_output;
    std::vector<float> fc1_output;
};
