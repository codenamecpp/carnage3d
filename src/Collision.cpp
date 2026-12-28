#include "stdafx.h"
#include "Collision.h"
#include "Box2D_Helpers.h"
#include "Collider.h"
#include "PhysicsBody.h"

// Get normal that points to object with fixture
static glm::vec2 GetNormalToObject(const b2WorldManifold& wmanifold, b2Contact* box2Contact, const b2Fixture* objectFixture)
{
    // box2d normal points from fixture A to fixture B
    const glm::vec2 normal = convert_vec2(wmanifold.normal);
    return (objectFixture == box2Contact->GetFixtureA()) ? -normal : normal;
}

// @returns number of points
static int GetContactPoints(b2Contact* box2Contact, b2Fixture* objectFixture, ContactPoint (&contactPoints)[MaxCollisionContactPoints])
{
    const int pointsCount = std::min(box2Contact->GetManifold()->pointCount, MaxCollisionContactPoints);
    if (pointsCount > 0)
    {
        b2WorldManifold wmanifold;
        box2Contact->GetWorldManifold(&wmanifold);

        const glm::vec2 normal = GetNormalToObject(wmanifold, box2Contact, objectFixture);
        const float positionY = b2Fixture_get_collider(objectFixture)->mPhysicsBody->mPositionY;
        for (int icurrPoint = 0; icurrPoint < pointsCount; ++icurrPoint)
        {
            contactPoints[icurrPoint] = ContactPoint(convert_vec2(wmanifold.points[icurrPoint]), positionY, normal, wmanifold.separations[icurrPoint]);
        }
    }
    return pointsCount;
}

bool Contact::GetRelativeVelocity(int contactPointIndex, glm::vec2& outputVelocity) const
{
    if ((mContactPointsCount == 0) || (contactPointIndex < 0) || (contactPointIndex >= mContactPointsCount))
    {
        debug_assert(false);
        return false;
    }

    PhysicsBody* thisBody = mThisCollider->mPhysicsBody;
    PhysicsBody* thatBody = mThatCollider->mPhysicsBody;
    debug_assert(thisBody);
    debug_assert(thatBody);

    if (thisBody && thatBody)
    {
        glm::vec2 velocityA = thisBody->GetLinearVelocityFromWorldPoint(mContactPoints[contactPointIndex].mPosition);
        glm::vec2 velocityB = thatBody->GetLinearVelocityFromWorldPoint(mContactPoints[contactPointIndex].mPosition);
        outputVelocity = velocityA - velocityB;
        return true;
    }
    return false;
}

bool Contact::GetRelativeVelocity(glm::vec2& outputVelocity) const
{
    if (mContactPointsCount > 0)
        return GetRelativeVelocity(0, outputVelocity);

    return false;
}

bool Contact::HasContactPoints() const
{
    return mContactPointsCount > 0;
}

void Contact::SetupWithBox2Data(b2Contact* box2Contact, b2Fixture* thisFixture, b2Fixture* thatFixture)
{
    debug_assert(box2Contact);
    debug_assert(thisFixture);
    debug_assert(thatFixture);

    mThisObject = nullptr;
    mThatObject = nullptr;
    mThisCollider = b2Fixture_get_collider(thisFixture);
    mThatCollider = b2Fixture_get_collider(thatFixture);

    debug_assert(mThisCollider);
    debug_assert(mThatCollider);

    mThisObject = mThisCollider->mGameObject;
    mThatObject = mThatCollider->mGameObject;
    debug_assert(mThisObject);
    debug_assert(mThatObject);
    debug_assert(mThisCollider->mGameObject != mThatCollider->mGameObject);

    mContactPointsCount = GetContactPoints(box2Contact, thisFixture, mContactPoints);
}

//////////////////////////////////////////////////////////////////////////

void Collision::SetupWithBox2Data(b2Contact* box2Contact, b2Fixture* thisFixture, b2Fixture* thatFixture, float impactSpeed)
{
    mContactInfo.SetupWithBox2Data(box2Contact, thisFixture, thatFixture);
    mImpactSpeed = impactSpeed;
}

//////////////////////////////////////////////////////////////////////////

bool MapCollision::HasContactPoints() const
{
    return mContactPointsCount > 0;
}

void MapCollision::SetupWithBox2Data(b2Contact* box2Contact, b2Fixture* objectFixture, const MapBlockInfo* mapBlockInfo, float impactSpeed)
{
    debug_assert(box2Contact);
    debug_assert(objectFixture);
    debug_assert(mapBlockInfo);

    mMapBlockInfo = mapBlockInfo;
    mImpactSpeed = impactSpeed;
    mThisObject = nullptr;
    mThisCollider = b2Fixture_get_collider(objectFixture);

    debug_assert(mThisCollider);

    mThisObject = mThisCollider->mGameObject;
    debug_assert(mThisObject);

    mContactPointsCount = GetContactPoints(box2Contact, objectFixture, mContactPoints);
}
