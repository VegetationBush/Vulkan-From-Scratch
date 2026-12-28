struct VSInput {
    float3 inPosition;
    float3 inColor;
    float2 inTexCoord;
};

struct UniformBuffer {
    float4x4 model;
    float4x4 view;
    float4x4 proj;
};
ConstantBuffer<UniformBuffer> ubo; // constantbuffer means something that is updated
                                   // by the cpu and is remains constant throughout the render

struct VSOutput {
    float4 pos : SV_Position;
    float3 fragColor;
    float2 fragTexCoord;
};

/*
    4x4 transformation matrix explanation (trying to be as intuitive as possible):

    | 1 0 0 tx |   | x |    't' signifies "translation", so
    | 0 1 0 ty |   | y |    'tx' means "translation in x"
    | 0 0 1 tz | * | z |
    | 0 0 0 1  |   | 1 |

    An example of "translation":
    x = 1x + 0y + 0z + 1tx = x + tx   (where 'tx' is a constant term, i.e., translation)

    ----------

    Rotation happens with the top left 3x3 matrix. To understand, we must derive the
    formula.

    We know that:
    x = rcos(Φ)   and   y = rsin(Φ)

    Say we want to know what x and y are after rotating by θ along the z axis:
    Φ' = Φ + θ

    We get:
    x = rcos(Φ + θ)   and   y = rsin(Φ + θ)

    And using trig identities
    x' = rcos(Φ)cos(θ) - rsin(Φ)sin(θ)   and   y' = rsin(Φ)cos(θ) + rcos(Φ)sin(θ)
   
    Subbing back in in x and y we get:
    x' = xcos(θ) - ysin(θ)   and   y' = xsin(θ) + ycos(θ)

    Which is equal to this matrix:

    | cos(0) -sin(θ) - |
    | sin(θ) cos(θ)  - |
    |   -      -     - |

    And the same pattern can be used to solve for rotations along the x and y axis.

    If a rotation were to be applied to multiple axis at once, the resulting
    transformation matrix would be calculated as such:
    Rx * Ry * Rz

    ----------

    Scaling values is also very easy. Simply multiply use a scaling matrix:

    | sx 0  0  0 |   | x |
    | 0  sy 0  0 |   | y |
    | 0  0  sz 0 | * | z |
    | 0  0  0  1 |   | 1 |

    you end up with:
    x = sx*x   y = sy*y   z = sz*z

*/

[shader("vertex")]
VSOutput vertMain(VSInput input) {
    VSOutput output;

    // MVP (Model View Projection) matrix
    output.pos = mul( // convert to view space
        ubo.proj,
        mul( // convert to model space
            ubo.view,
            mul( // convert to world space
                ubo.model,
                float4(input.inPosition, 1.0)
            )
        )
    );
    output.fragTexCoord = input.inTexCoord;
    output.fragColor = input.inColor;
    return output;
}

[[vk::binding(1, 0)]]
Sampler2D texture;

[shader("fragment")]
float4 fragMain(VSOutput vertIn) : SV_TARGET {
    return float4(texture.Sample(vertIn.fragTexCoord).rgb, 1.0);
}