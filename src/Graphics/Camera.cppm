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
    public:
        //TODO: Do something with this...
        enum class Projection : std::uint8_t
        {
            Orthographic, Perspective
        };

        Camera() noexcept = default;
        explicit Camera(EntityCreationKey key, Vec3f position = { 0.f, 0.f, 0.f }, EulerAnglesDegf angle = { .yaw = Degree{0.f}, .pitch = Degree{0.f}, .roll = Degree{0.f} }, Degreef field_of_view = Degreef{ . value = 45.f }, float near = 0.1f, float far = 100.f) noexcept;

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

        [[nodiscard]] Mat4x4f getProjectionMatrix(float aspectRatio) const noexcept;
        [[nodiscard]] Mat4x4f getProjectionMatrix(Rectf viewRect) const noexcept;
    private:
        Entity m_entity{};
        float m_near = 0.1f;
        float m_far = 100.f;
        Degreef m_field_of_view = Degreef{ .value = 45.f };
    };
}

namespace ikk
{
    Camera::Camera(EntityCreationKey key, Vec3f position, EulerAnglesDegf angle, Degreef field_of_view, float near, float far) noexcept
        : m_entity(key), m_near(near), m_far(far), m_field_of_view(field_of_view)
    {
        assert(near > 0.f);
        assert(far > near);

        this->m_entity.addComponent<Transform3D>(position, angle);
    }

    const Transform3D& Camera::getTransform() const noexcept
    {
        return *this->m_entity.getComponent<Transform3D>();
    }

    Transform3D& Camera::getTransform() noexcept
    {
        return *this->m_entity.getComponent<Transform3D>();
    }

    float Camera::getNearPlane() const noexcept
    {
        return this->m_near;
    }

    float Camera::getFarPlane() const noexcept
    {
        return this->m_far;
    }

    Degreef Camera::getFieldOfView() const noexcept
    {
        return this->m_field_of_view;
    }

    void Camera::setNearPlane(float near) noexcept
    {
        this->m_near = near;
    }

    void Camera::setFarPlane(float far) noexcept
    {
        this->m_far = far;
    }

    void Camera::setFieldOfView(Degreef field_of_view) noexcept
    {
        this->m_field_of_view = field_of_view;
    }

    Mat4x4f Camera::getViewMatrix() const noexcept
    {
        const Transform3D& transform = this->getTransform();
        const auto rotation = transform.getWorldRotation();
        const Vec3f up = rotation * Vec3f::Y();
        const Vec3f right = rotation * Vec3f::X();
        const Vec3f direction = rotation * Vec3f::Z();
        const Vec3f position = transform.getWorldPosition();

        Mat4x4f result{1.f};

        result.at<0, 0>() = right.x();
        result.at<0, 1>() = right.y();
        result.at<0, 2>() = right.z();
        result.at<0, 3>() = -right.dot(position);

        result.at<1, 0>() = up.x();
        result.at<1, 1>() = up.y();
        result.at<1, 2>() = up.z();
        result.at<1, 3>() = -up.dot(position);

        result.at<2, 0>() = -direction.x();
        result.at<2, 1>() = -direction.y();
        result.at<2, 2>() = -direction.z();
        result.at<2, 3>() = direction.dot(position);

        return result;
    }

    Mat4x4f Camera::getProjectionMatrix(float aspectRatio) const noexcept
    {
        const float tanHalfFov = std::tanf(this->m_field_of_view.toRadian().value / 2.f);

        Mat4x4f result{0.f};

        result.at<0, 0>() = 1.f / (aspectRatio * tanHalfFov);

        result.at<1, 1>() = 1.f / tanHalfFov;

        result.at<2, 2>() = -(this->m_far + this->m_near) / (this->m_far - this->m_near);
        result.at<2, 3>() = -(2.f * this->m_far * this->m_near) / (this->m_far - this->m_near);

        result.at<3, 2>() = -1.f;

        return result;
    }

    Mat4x4f Camera::getProjectionMatrix(Rectf viewRect) const noexcept
    {
        const float left = viewRect.getLeft();
        const float top = viewRect.getTop();
        const float right = viewRect.getRight();
        const float bottom = viewRect.getBottom();

        Mat4x4f result{1.f};

        result.at<0, 0>() = 2.f / viewRect.getWidth();
        result.at<1, 1>() = 2.f / viewRect.getHeight();
        result.at<2, 2>() = -2.f / (this->m_far - this->m_near);

        result.at<0, 3>() = -(right + left) / viewRect.getWidth();
        result.at<1, 3>() = -(bottom + top) / viewRect.getHeight();
        result.at<2, 3>() = -(this->m_far + this->m_near) / (this->m_far - this->m_near);

        return result;
    }
}
