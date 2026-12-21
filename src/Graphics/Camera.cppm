export module Camera;

import std;

import Angle;
import Assert;
import Entity;
import EntityContext;
import EulerAngles;
import Matrix;
import Rect;
import Transform;
import Vector;

export namespace ikk
{
    class Camera final
    {
        struct DefaultData
        {
            inline static constexpr Degreef fieldOfView = Degreef{ .value = 45.f };
            inline static constexpr float nearPlaneDistance = 0.001f;
            inline static constexpr float farPlaneDistance = 10000.f;
        };
    public:
        enum class Projection : std::uint8_t
        {
            Orthographic, Perspective
        };

        Camera() noexcept = default;
        explicit Camera(const EntityCreationKey& key,
            Vec3f position = { 0.f, 0.f, 0.f },
            EulerAnglesDegf angle = { .yaw = Degree{0.f}, .pitch = Degree{0.f}, .roll = Degree{0.f} },
            Degreef fieldOfView = DefaultData::fieldOfView,
            float nearPlaneDistance = DefaultData::nearPlaneDistance, float farPlaneDistance = DefaultData::farPlaneDistance) noexcept;

        Camera(const Camera&) noexcept = default;
        Camera(Camera&&) noexcept = default;

        Camera& operator=(const Camera&) noexcept = default;
        Camera& operator=(Camera&&) noexcept = default;

        ~Camera() noexcept = default;

        [[nodiscard]] const Transform3D& getTransform() const noexcept;
        [[nodiscard]] Transform3D& getTransform() noexcept;

        [[nodiscard]] float getNearPlane() const noexcept;
        [[nodiscard]] float getFarPlane() const noexcept;
        [[nodiscard]] Degreef getFieldOfView() const noexcept;

        void setNearPlane(float near) noexcept;
        void setFarPlane(float far) noexcept;
        void setFieldOfView(Degreef field_of_view) noexcept;

        [[nodiscard]] Mat4x4f getViewMatrix() const noexcept;

        template<Projection P = Projection::Perspective>
        [[nodiscard]] Mat4x4f getProjectionMatrix(float aspectRatio) const noexcept requires (P == Projection::Perspective);

        template<Projection P = Projection::Orthographic>
        [[nodiscard]] Mat4x4f getProjectionMatrix(Rectf viewRect) const noexcept requires (P == Projection::Orthographic);
    private:
        Entity m_entity{};
        float m_nearPlaneDistance = DefaultData::nearPlaneDistance;
        float m_farPlaneDistance = DefaultData::farPlaneDistance;
        Degreef m_fieldOfView = DefaultData::fieldOfView;
    };
}

namespace ikk
{
    Camera::Camera(const EntityCreationKey& key,
        Vec3f position, EulerAnglesDegf angle, Degreef fieldOfView, float nearPlaneDistance, float farPlaneDistance) noexcept
        : m_entity(key), m_nearPlaneDistance(nearPlaneDistance), m_farPlaneDistance(farPlaneDistance), m_fieldOfView(fieldOfView)
    {
        assert(this->m_nearPlaneDistance > 0.f);
        assert(this->m_farPlaneDistance > this->m_nearPlaneDistance);
        assert(this->m_fieldOfView.value > 0.f);
        assert(this->m_fieldOfView.value < 180.f);

        this->m_entity.addComponent<Transform3D>(position, angle);
    }

    const Transform3D& Camera::getTransform() const noexcept
    {
        assert(this->m_entity.isValid() == true);
        return *this->m_entity.getComponent<Transform3D>();
    }

    Transform3D& Camera::getTransform() noexcept
    {
        assert(this->m_entity.isValid() == true);
        return *this->m_entity.getComponent<Transform3D>();
    }

    float Camera::getNearPlane() const noexcept
    {
        return this->m_nearPlaneDistance;
    }

    float Camera::getFarPlane() const noexcept
    {
        return this->m_farPlaneDistance;
    }

    Degreef Camera::getFieldOfView() const noexcept
    {
        return this->m_fieldOfView;
    }

    void Camera::setNearPlane(float near) noexcept
    {
        this->m_nearPlaneDistance = near;
        assert(this->m_nearPlaneDistance > 0.f);
        assert(this->m_farPlaneDistance > this->m_nearPlaneDistance);
    }

    void Camera::setFarPlane(float far) noexcept
    {
        this->m_farPlaneDistance = far;
        assert(this->m_nearPlaneDistance > 0.f);
        assert(this->m_farPlaneDistance > this->m_nearPlaneDistance);
    }

    void Camera::setFieldOfView(Degreef field_of_view) noexcept
    {
        this->m_fieldOfView = field_of_view;
        assert(this->m_fieldOfView.value > 0.f);
        assert(this->m_fieldOfView.value < 180.f);
    }

    Mat4x4f Camera::getViewMatrix() const noexcept
    {
        return this->getTransform().getWorldMatrix().inverted();
    }

    template<Camera::Projection P>
    Mat4x4f Camera::getProjectionMatrix(float aspectRatio) const noexcept requires (P == Projection::Perspective)
    {
        assert(aspectRatio > 0.f);

        const float tanHalfFov = std::tan(this->m_fieldOfView.toRadian().value / 2.f);

        Mat4x4f result{0.f};

        result.at<0, 0>() = 1.f / (aspectRatio * tanHalfFov);

        result.at<1, 1>() = 1.f / tanHalfFov;

        result.at<2, 2>() = (this->m_farPlaneDistance + this->m_nearPlaneDistance) / (this->m_farPlaneDistance - this->m_nearPlaneDistance);
        result.at<2, 3>() = -(2.f * this->m_farPlaneDistance * this->m_nearPlaneDistance) / (this->m_farPlaneDistance - this->m_nearPlaneDistance);

        result.at<3, 2>() = 1.f;

        return result;
    }

    template<Camera::Projection P>
    Mat4x4f Camera::getProjectionMatrix(Rectf viewRect) const noexcept requires (P == Projection::Orthographic)
    {
        assert(viewRect.getWidth() != 0.f);
        assert(viewRect.getHeight() != 0.f);

        const float left = viewRect.getLeft();
        const float top = viewRect.getTop();
        const float right = viewRect.getRight();
        const float bottom = viewRect.getBottom();

        Mat4x4f result{1.f};

        result.at<0, 0>() = 2.f / viewRect.getWidth();
        result.at<1, 1>() = 2.f / viewRect.getHeight();
        result.at<2, 2>() = 2.f / (this->m_farPlaneDistance - this->m_nearPlaneDistance);

        result.at<0, 3>() = -(right + left) / viewRect.getWidth();
        result.at<1, 3>() = -(bottom + top) / viewRect.getHeight();
        result.at<2, 3>() = -(this->m_farPlaneDistance + this->m_nearPlaneDistance) / (this->m_farPlaneDistance - this->m_nearPlaneDistance);

        return result;
    }
}