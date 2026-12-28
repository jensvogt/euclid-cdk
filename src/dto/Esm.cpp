// SPDX-License-Identifier: Apache-2.0

// Euclid includes
#include <euclid/cdk/dto/Esm.h>
// For LifecycleStandard: an object that says nothing about its lifecycle is online.
#include <euclid/cdk/esm/Esm.h>

namespace Euclid::CDK::ESM {

    Bucket ToBucket(const boost::json::value &value) {
        return {
                .name = Json::Text(value, "name"),
                .ern = Json::Text(value, "ern"),
                .owner = Json::Text(value, "owner"),
                .size = Json::Number(value, "size"),
                .objects = Json::Number(value, "objects"),
                .tags = Json::StringMap(value, "tags"),
                .encrypted = Json::Flag(value, "encrypted"),
                .encryptionKeyErn = Json::Text(value, "encryptionKeyErn"),
                .internal = Json::Flag(value, "internal"),
                .priority = Json::Text(value, "priority"),
                .versioning = Json::Flag(value, "versioning"),
                .maxVersions = Json::Number(value, "maxVersions"),
                .directories = Json::Number(value, "directories"),
                .stopped = Json::Flag(value, "stopped"),
                .created = Json::Text(value, "created"),
                .modified = Json::Text(value, "modified"),
        };
    }

    BucketVersioningResult ToBucketVersioningResult(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .name = Json::Text(value, "name"),
                .versioning = Json::Flag(value, "versioning"),
                .maxVersions = Json::Number(value, "maxVersions"),
        };
    }

    ObjectVersion ToObjectVersion(const boost::json::value &value) {
        return {
                .versionId = Json::Text(value, "versionId"),
                .latest = Json::Flag(value, "latest"),
                .size = Json::Number(value, "size"),
                .md5Sum = Json::Text(value, "md5Sum"),
                .contentType = Json::Text(value, "contentType"),
                .status = Json::Text(value, "status"),
                .lifecycleState = Json::Text(value, "lifecycleState"),
                .owner = Json::Text(value, "owner"),
                .modified = Json::Text(value, "modified"),
        };
    }

    ObjectVersions ToObjectVersions(const boost::json::value &value) {

        ObjectVersions versions{
                .bucketErn = Json::Text(value, "bucketErn"),
                .key = Json::Text(value, "key"),
                .ern = Json::Text(value, "ern"),
                .versioning = Json::Flag(value, "versioning"),
                .versions = {},
                .total = Json::Number(value, "total"),
                .maxVersions = Json::Number(value, "maxVersions"),
        };
        for (const auto &document: Json::Documents(value, "versions")) {
            versions.versions.push_back(ToObjectVersion(document));
        }
        return versions;
    }

    LifecycleRule ToLifecycleRule(const boost::json::value &value) {
        return {
                .id = Json::Text(value, "id"),
                .prefix = Json::Text(value, "prefix"),
                .archiveAfterDays = Json::Number(value, "archiveAfterDays"),
                .restoreDays = Json::Number(value, "restoreDays"),
                // Defaulted true, as the server does when a rule says nothing: a rule written
                // without the field is one that applies.
                .enabled = Json::Flag(value, "enabled", true),
        };
    }

    BucketLifecycle ToBucketLifecycle(const boost::json::value &value) {

        BucketLifecycle lifecycle{
                .ern = Json::Text(value, "ern"),
                .name = Json::Text(value, "name"),
                .rules = {},
        };
        for (const auto &document: Json::Documents(value, "rules")) {
            lifecycle.rules.push_back(ToLifecycleRule(document));
        }
        return lifecycle;
    }

    ObjectLifecycle ToObjectLifecycle(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .bucketErn = Json::Text(value, "bucketErn"),
                .key = Json::Text(value, "key"),
                .lifecycleState = Json::Text(value, "lifecycleState"),
                // Sent only when they apply, and empty is how "does not apply" reads here.
                .archivedAt = Json::Text(value, "archivedAt"),
                .restoredAt = Json::Text(value, "restoredAt"),
                .restoredUntil = Json::Text(value, "restoredUntil"),
                .archiveFile = Json::Text(value, "archiveFile"),
        };
    }

    BucketStateResult ToBucketStateResult(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .name = Json::Text(value, "name"),
                .stopped = Json::Flag(value, "stopped"),
                // One of the two is sent, depending on which way the bucket went.
                .held = Json::Number(value, "held"),
                .released = Json::Number(value, "released"),
        };
    }

    VerifyProblem ToVerifyProblem(const boost::json::value &value) {
        return {
                .key = Json::Text(value, "key"),
                .ern = Json::Text(value, "ern"),
                .problem = Json::Text(value, "problem"),
                .recordedSize = Json::Number(value, "recordedSize"),
                .fileSize = Json::Number(value, "fileSize"),
                .expectedFileSize = Json::Number(value, "expectedFileSize"),
                .internalName = Json::Text(value, "internalName"),
                .internalDir = Json::Text(value, "internalDir"),
                // Sent only when the kind of problem does not say it all, so empty is the ordinary
                // case rather than a server that forgot.
                .detail = Json::Text(value, "detail"),
                .created = Json::Text(value, "created"),
        };
    }

    VerifyResult ToVerifyResult(const boost::json::value &value) {

        VerifyResult result{
                .bucketErn = Json::Text(value, "bucketErn"),
                .afterKey = Json::Text(value, "afterKey"),
                .scanned = Json::Number(value, "scanned"),
                .checked = Json::Number(value, "checked"),
                .skipped = Json::Number(value, "skipped"),
                .problems = {},
                .nextKey = Json::Text(value, "nextKey"),
        };
        for (const auto &document: Json::Documents(value, "problems")) {
            result.problems.push_back(ToVerifyProblem(document));
        }
        return result;
    }

    ObjectListing ToObjectListing(const boost::json::value &value) {

        ObjectListing listing{
                .objects = ToPage<Object>(value, "objects", ToObject),
                .commonPrefixes = Json::Strings(value, "commonPrefixes"),
        };
        return listing;
    }

    Object ToObject(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .bucketErn = Json::Text(value, "bucketErn"),
                .key = Json::Text(value, "key"),
                .size = Json::Number(value, "size"),
                .status = Json::Text(value, "status"),
                .contentType = Json::Text(value, "contentType"),
                .md5Sum = Json::Text(value, "md5Sum"),
                .encrypted = Json::Flag(value, "encrypted"),
                .attributes = COM::ToVariantMap(value, "attributes"),
                .created = Json::Text(value, "created"),
                .modified = Json::Text(value, "modified"),
                .versionId = Json::Text(value, "versionId"),
                .lastAccessed = Json::Text(value, "lastAccessed"),
                // Defaulted to STANDARD, as the server's own model does: an object that says
                // nothing about its lifecycle is online, and reading an absent field as archived
                // would report a whole bucket as unreachable.
                .lifecycleState = Json::Text(value, "lifecycleState").empty()
                                          ? std::string(LifecycleStandard)
                                          : Json::Text(value, "lifecycleState"),
                .restoredUntil = Json::Text(value, "restoredUntil"),
        };
    }

    BucketEvent ToBucketEvent(const boost::json::value &value) {
        return {
                .eventType = Json::Text(value, "eventType"),
                .bucketErn = Json::Text(value, "bucketErn"),
                .key = Json::Text(value, "key"),
                .ern = Json::Text(value, "ern"),
                .size = Json::Number(value, "size"),
                .contentType = Json::Text(value, "contentType"),
                .md5Sum = Json::Text(value, "md5Sum"),
                .attributes = COM::ToVariantMap(value, "attributes"),
                .systemAttributes = COM::ToVariantMap(value, "systemAttributes"),
        };
    }

    ObjectAttribute ToObjectAttribute(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .name = Json::Text(value, "name"),
                .value = COM::ToVariant(Json::Child(value, "value")),
        };
    }

    CreateBucketResult ToCreateBucketResult(const boost::json::value &value) {
        return {.name = Json::Text(value, "name"), .ern = Json::Text(value, "ern")};
    }

    RenameBucketResult ToRenameBucketResult(const boost::json::value &value) {
        return {
                .name = Json::Text(value, "name"),
                .ern = Json::Text(value, "ern"),
                .objects = Json::Number(value, "objects"),
                .subscriptions = Json::Number(value, "subscriptions"),
                .applications = Json::Number(value, "applications"),
                .grants = Json::Number(value, "grants"),
                .routes = Json::Number(value, "routes"),
        };
    }

    CopyBucketResult ToCopyBucketResult(const boost::json::value &value) {
        return {
                .name = Json::Text(value, "name"),
                .ern = Json::Text(value, "ern"),
                .jobId = Json::Text(value, "jobId"),
                .sourceObjects = Json::Number(value, "sourceObjects"),
                .sourceSize = Json::Number(value, "sourceSize"),
        };
    }

    CopyJob ToCopyJob(const boost::json::value &value) {
        return {
                .jobId = Json::Text(value, "jobId"),
                .sourceErn = Json::Text(value, "sourceErn"),
                .targetErn = Json::Text(value, "targetErn"),
                .state = Json::Text(value, "state"),
                .copiedObjects = Json::Number(value, "copiedObjects"),
                .copiedSize = Json::Number(value, "copiedSize"),
                .linkedObjects = Json::Number(value, "linkedObjects"),
                .skippedObjects = Json::Number(value, "skippedObjects"),
                .lastKey = Json::Text(value, "lastKey"),
                .started = Json::Text(value, "started"),
                .modified = Json::Text(value, "modified"),
                // Sent only once they apply, and empty is how "not yet" and "did not" read here.
                .finished = Json::Text(value, "finished"),
                .error = Json::Text(value, "error"),
        };
    }

    ObjectCount ToObjectCount(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .prefix = Json::Text(value, "prefix"),
                .matchType = Json::Text(value, "matchType"),
                .includeDirectories = Json::Flag(value, "includeDirectories"),
                .count = Json::Number(value, "count"),
                .source = Json::Text(value, "source"),
        };
    }

    SetBucketInternalResult ToSetBucketInternalResult(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .name = Json::Text(value, "name"),
                .internal = Json::Flag(value, "internal"),
        };
    }

    SetBucketPriorityResult ToSetBucketPriorityResult(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .name = Json::Text(value, "name"),
                .priority = Json::Text(value, "priority"),
        };
    }

    DeleteBucketResult ToDeleteBucketResult(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .count = Json::Number(value, "objects"),
                .jobId = Json::Text(value, "jobId"),
                .background = Json::Flag(value, "async"),
        };
    }

    AbortUploadResult ToAbortUploadResult(const boost::json::value &value) {
        return {
                .uploadId = Json::Text(value, "uploadId"),
                .bucketErn = Json::Text(value, "bucketErn"),
                .key = Json::Text(value, "key"),
                .parts = Json::Number(value, "parts"),
                .objectRemoved = Json::Flag(value, "objectRemoved"),
        };
    }

    PurgeBucketResult ToPurgeBucketResult(const boost::json::value &value) {
        // "count" when the purge ran inline, "objects" when it was taken on: the same figure at two
        // points in the same work, and count reads it either way rather than a zero that only means
        // the other field name was used.
        const auto count = Json::Number(value, "count");
        return {
                .ern = Json::Text(value, "ern"),
                .count = count != 0 ? count : Json::Number(value, "objects"),
                .jobId = Json::Text(value, "jobId"),
                .background = Json::Flag(value, "async"),
        };
    }

    DeleteObjectsResult ToDeleteObjectsResult(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .asked = Json::Number(value, "asked"),
                .objects = Json::Number(value, "objects"),
                .background = Json::Flag(value, "async"),
        };
    }

    TouchObjectResult ToTouchObjectResult(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .bucketName = Json::Text(value, "bucketName"),
                .prefix = Json::Text(value, "prefix"),
                .objects = Json::Number(value, "objects"),
                .background = Json::Flag(value, "async"),
                .matchType = Json::Text(value, "matchType"),
        };
    }

    EnableEncryptionResult ToEnableEncryptionResult(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .name = Json::Text(value, "name"),
                .keyErn = Json::Text(value, "keyErn"),
                .keyId = Json::Text(value, "keyId"),
                .algorithm = Json::Text(value, "algorithm"),
                .keyCreated = Json::Flag(value, "keyCreated"),
                .existingObjects = Json::Number(value, "existingObjects"),
        };
    }

    DisableEncryptionResult ToDisableEncryptionResult(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .name = Json::Text(value, "name"),
                .previousKeyErn = Json::Text(value, "previousKeyErn"),
                .previousKeyId = Json::Text(value, "previousKeyId"),
                .encryptedObjects = Json::Number(value, "encryptedObjects"),
        };
    }

    StoredObject ToStoredObject(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .bucketErn = Json::Text(value, "bucketErn"),
                .key = Json::Text(value, "key"),
                .size = Json::Number(value, "size"),
                .status = Json::Text(value, "status"),
                .contentType = Json::Text(value, "contentType"),
                .md5Sum = Json::Text(value, "md5Sum"),
                .versionId = Json::Text(value, "versionId"),
                .unchanged = Json::Flag(value, "unchanged"),
        };
    }

    DeleteVersionResult ToDeleteVersionResult(const boost::json::value &value) {
        return {
                .ern = Json::Text(value, "ern"),
                .versionId = Json::Text(value, "versionId"),
                .currentVersionId = Json::Text(value, "currentVersionId"),
        };
    }

    CreateUploadResult ToCreateUploadResult(const boost::json::value &value) {
        return {
                .uploadId = Json::Text(value, "uploadId"),
                .bucketErn = Json::Text(value, "bucketErn"),
                .key = Json::Text(value, "key"),
        };
    }

    CreateDownloadResult ToCreateDownloadResult(const boost::json::value &value) {
        return {
                .downloadId = Json::Text(value, "downloadId"),
                .bucketErn = Json::Text(value, "bucketErn"),
                .key = Json::Text(value, "key"),
                .ern = Json::Text(value, "ern"),
                .size = Json::Number(value, "size"),
                .contentType = Json::Text(value, "contentType"),
        };
    }

}// namespace Euclid::CDK::ESM
