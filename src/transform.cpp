#include "transform.h"

void updateTransformMatrices(Transform *t)
{
	mat4 worldTransform;

	mat4 T = glm::translate(mat4(1.0f), t->localPosition);
	mat4 R = glm::mat4_cast(glm::normalize(t->localRotation));
	mat4 S = glm::scale(mat4(1.0f), t->localScale);
	worldTransform = T * R * S;
	t->worldRotation = t->localRotation;

	// if (t->parentId != INVALID_ID) {
	// 	Transform *parent = s->entityMap[t->parentId]->transform;
	// 	// t->worldRotation = t->worldRotation * parent->localRotation;
	// 	t->worldRotation = parent->worldRotation * t->localRotation;
	// 	worldTransform = parent->worldTransform * worldTransform;
	// }

	t->worldTransform = worldTransform;

	// for (int i = 0; i < t->childIds.size(); i++) {
	// 	Entity *e = s->entityMap[t->childIds[i]];
	// 	updateTransformMatrices(s, e->transform);
	// }
}

vec3 getRight(Transform *t)
{
	return t->worldRotation * vec3(1.0f, 0.0f, 0.0f);
}

vec3 getUp(Transform *t)
{
	return t->worldRotation * vec3(0.0f, -1.0f, 0.0f);
}

vec3 getForward(Transform *t)
{
	return t->worldRotation * vec3(0.0f, 0.0f, 1.0f);
}

vec3 positionFromMatrix(mat4 &matrix)
{
	return vec3(matrix[3]);
}

vec3 scaleFromMatrix(mat4 &matrix)
{
	vec3 scale;
	scale.x = length(vec3(matrix[0]));
	scale.y = length(vec3(matrix[1]));
	scale.z = length(vec3(matrix[2]));
	return scale;
}

vec3 getPosition(Transform *t)
{
	return positionFromMatrix(t->worldTransform);
}

vec3 getScale(Transform *t)
{
	return scaleFromMatrix(t->worldTransform);
}

void setPositionPhysics(Transform *t, vec3 position)
{
	// if (t->parentId == INVALID_ID) {
	t->localPosition = position;
	// } else {
	// 	Transform *parent = s->entityMap[t->parentId]->transform;
	// 	t->localPosition = glm::vec3(glm::inverse(parent->worldTransform) * vec4(position, 1.0f));
	// }

	updateTransformMatrices(t);
}

void setPosition(Transform *t, vec3 position)
{
	// if (t->parentId == INVALID_ID) {
	t->localPosition = position;
	// } else {
	// 	Transform *parent = s->entityMap[t->parentId]->transform;
	// 	t->localPosition = glm::vec3(glm::inverse(parent->worldTransform) * vec4(position, 1.0f));
	// }

	updateTransformMatrices(t);

	// if (t->entity->rigidbody != nullptr) {
	// 	Rigidbody *rb = t->entity->rigidbody;
	// 	vec3 pos = getPosition(t);
	// 	b2BodyId bodyId = rb->bodyId;
	// 	b2Transform b2T = b2Body_GetTransform(rb->bodyId);
	// 	b2T.p = b2Vec2{ pos.x, pos.y };
	// 	b2Body_SetTransform(bodyId, b2T.p, b2T.q);
	// 	b2Body_SetAwake(bodyId, true);
	// 	b2Body_SetLinearVelocity(bodyId, b2Vec2{ 0.0f, 0.0f });
	// 	rb->lastPos = vec3(b2T.p.x, b2T.p.y, pos.z);
	// }
}

quat quatFromMatrix(mat4 &matrix)
{
	return quat(matrix);
}

quat getRotation(Transform *t)
{
	return t->worldRotation;
	// return quatFromMatrix(t->worldTransform);
}

void setRotation(Transform *t, quat r)
{
	// if (t->parentId == INVALID_ID) {
	t->localRotation = r;
	// } else {
	// 	Transform *parent = s->entityMap[t->parentId]->transform;
	// 	// quat       parentRotation = quatFromMatrix(parent->worldTransform);
	// 	quat parentRotation = parent->worldRotation;
	// 	t->localRotation = inverse(parentRotation) * r;
	// }

	updateTransformMatrices(t);
}

void setScale(Transform *t, vec3 scale)
{
	// if (t->parentId == INVALID_ID) {
	t->localScale = scale;
	// } else {
	// 	Transform *parent = s->entityMap[t->parentId]->transform;
	// 	t->localScale = scale / getScale(parent);
	// }

	updateTransformMatrices(t);
}

void setLocalPosition(Transform *t, vec3 localPosition)
{
	t->localPosition = localPosition;
	updateTransformMatrices(t);
}

void setLocalRotation(Transform *t, quat localRotation)
{
	t->localRotation = localRotation;
	updateTransformMatrices(t);
}

void setLocalScale(Transform *t, vec3 localScale)
{
	t->localScale = localScale;
	updateTransformMatrices(t);
}

// void removeParent(Scene *s, Transform *t)
// {
// 	if (t->parentId == INVALID_ID) {
// 		return;
// 	}
//
// 	Transform *parent = s->entityMap[t->parentId]->transform;
// 	std::vector<u32> &childIds = parent->childIds;
//
// 	t->localPosition = getPosition(t);
// 	t->localRotation = getRotation(t);
// 	t->localScale = getScale(t);
// 	childIds.erase(std::remove(childIds.begin(), childIds.end(), t->entityId), childIds.end());
// 	t->parentId = INVALID_ID;
// 	updateTransformMatrices(s, t);
// }
//
// void setParent(Scene *s, Transform *child, Transform *parent)
// {
// 	removeParent(s, child);
//
// 	if (parent != nullptr) {
// 		mat4 parentWorldToLocalMatrix = glm::inverse(parent->worldTransform) * child->worldTransform;
//
// 		child->localPosition = positionFromMatrix(parentWorldToLocalMatrix);
// 		child->localRotation = quatFromMatrix(parentWorldToLocalMatrix);
// 		// child->localRotation = inverse(parent->worldRotation) * child->localRotation;
// 		child->localScale = scaleFromMatrix(parentWorldToLocalMatrix);
//
// 		parent->childIds.push_back(child->entityId);
// 		child->parentId = parent->entityId;
// 		updateTransformMatrices(s, parent);
// 	}
// }
