// SPDX-License-Identifier: Apache-2.0

// C++ includes
#include <tuple>

// Euclid includes
#include <euclid/cdk/Errors.h>
#include <euclid/cdk/Json.h>
#include <euclid/cdk/ens/Ens.h>

namespace Euclid::CDK::ENS {

    namespace {

        /**
         * @brief A subscription's filter as the server reads it: an object of strings, which is
         * {} rather than null when there is nothing in it.
         */
        boost::json::object filterOf(const std::map<std::string, std::string> &filter) {
            boost::json::object json;
            for (const auto &[name, pattern]: filter) json[name] = pattern;
            return json;
        }

    }// namespace

    Ens::Ens(const EAM::Session &session) : ModuleClient(session, std::string(ENS::Target)) {}

    // -- topics -------------------------------------------------------------------------------------

    CreateTopicResult Ens::CreateTopic(const std::string &name, const long maxMessageLength) const {
        return ToCreateTopicResult(Call("create-topic", {{"name", name}, {"maxMessageLength", maxMessageLength}}));
    }

    void Ens::DeleteTopic(const std::string &ern) const {
        std::ignore = Call("delete-topic", {{"ern", ern}});
    }

    Page<Topic> Ens::ListTopics(const ListOptions &options) const {
        return ToPage<Topic>(Call("list-topics", ListPayload(options, "name")), "topics", ToTopic);
    }

    Topic Ens::GetTopic(const std::string &nameOrErn) const {
        // Sent as whichever of the two it is: the server resolves a name against the session's own
        // account and namespace, and a name put in the ERN field would simply not be found.
        const boost::json::object payload = nameOrErn.starts_with("ern:")
                                                    ? boost::json::object{{"ern", nameOrErn}}
                                                    : boost::json::object{{"name", nameOrErn}};
        return ToTopic(Call("get-topic", payload).at("topic"));
    }

    Message Ens::GetMessage(const std::string &messageId) const {
        return ToMessage(Call("get-message", {{"messageId", messageId}}).at("message"));
    }

    std::string Ens::GetTopicErn(const std::string &name) const {
        return TextOf("get-topic-ern", {{"name", name}}, "ern");
    }

    bool Ens::ExistsTopic(const std::string &name) const {
        try {
            std::ignore = GetTopicErn(name);
        } catch (const ServiceError &error) {
            if (error.Status() == 404) return false;
            throw;
        }
        return true;
    }

    TopicMetadata Ens::GetTopicMetadata(const std::string &ern) const {
        return ToTopicMetadata(Call("get-topic-metadata", {{"ern", ern}}));
    }

    TopicStateResult Ens::StopTopic(const std::string &ern) const {
        return SetTopicState("stop-topic", ern);
    }

    TopicStateResult Ens::StartTopic(const std::string &ern) const {
        return SetTopicState("start-topic", ern);
    }

    ResendResult Ens::ResendMessages(const std::string &ern, const std::string &messageId, const bool background) const {
        return ToResendResult(Call("resend-messages", {{"ern", ern}, {"messageId", messageId}, {"async", background}}));
    }

    TopicStateResult Ens::SetTopicState(const std::string &action, const std::string &ern) const {
        return ToTopicStateResult(Call(action, {{"ern", ern}}));
    }

    TopicRetentionResult Ens::SetTopicRetention(const std::string &ern, const long retentionPeriod) const {
        // -1 is the one negative that means something: keep everything. Anything below it is a typo
        // the server refuses too, said here so that it costs no round trip.
        if (retentionPeriod < RetentionForever) {
            throw EuclidError("retentionPeriod has to be seconds, 0 to follow the installation default, "
                              "or -1 to keep messages forever");
        }
        return ToTopicRetentionResult(Call("set-topic-retention", {{"ern", ern}, {"retentionPeriod", retentionPeriod}}));
    }

    long Ens::SetTopicMaxMessageLength(const std::string &ern, const long maxMessageLength) const {
        // Zero is not "no limit" on a topic, it is a topic that accepts nothing - and EQS reads the
        // same zero as "no limit of this queue's own". The two are different rules, and this is the
        // one the server holds ENS to.
        if (maxMessageLength <= 0) {
            throw EuclidError("maxMessageLength has to be a positive number of bytes; StopTopic() is what takes nothing for a while");
        }
        return NumberOf("set-topic-max-message-length", {{"ern", ern}, {"maxMessageLength", maxMessageLength}}, "maxMessageLength");
    }

    DeleteAfterDeliveryResult Ens::SetTopicDeleteAfterDelivery(const std::string &ern, const bool deleteAfterDelivery) const {
        const boost::json::object payload{{"ern", ern}, {"deleteAfterDelivery", deleteAfterDelivery}};
        return ToDeleteAfterDeliveryResult(Call("set-topic-delete-after-delivery", payload));
    }

    UpdateMessageBodyResult Ens::UpdateMessageBody(const std::string &messageId, const std::string &body) const {
        const boost::json::object payload{{"messageId", messageId}, {"body", body}};
        return ToUpdateMessageBodyResult(Call("update-message-body", payload));
    }

    void Ens::PurgeTopic(const std::string &ern) const {
        std::ignore = Call("purge-topic", {{"ern", ern}});
    }

    void Ens::PurgeAllTopics(const PurgeAllTopicsOptions &options) const {
        const boost::json::object payload{
                {"region", options.region.empty() ? Session().Region() : options.region},
                {"accountId", options.accountId.empty() ? Session().AccountId() : options.accountId},
                // The session's namespace unless the caller said otherwise, empty included: an empty
                // namespace is what the server reads as "every namespace of the account", so it has
                // to be possible to ask for it deliberately.
                {"nameSpace", options.nameSpaceSet ? options.nameSpace : Session().Namespace()},
        };
        std::ignore = Call("purge-all-topics", payload);
    }

    void Ens::AddTopicTag(const std::string &ern, const std::string &key, const std::string &value) const {
        std::ignore = Call("add-topic-tag", {{"ern", ern}, {"key", key}, {"value", value}});
    }

    void Ens::SetTopicTag(const std::string &ern, const std::string &key, const std::string &value) const {
        std::ignore = Call("set-topic-tag", {{"ern", ern}, {"key", key}, {"value", value}});
    }

    void Ens::DeleteTopicTag(const std::string &ern, const std::string &key) const {
        std::ignore = Call("delete-topic-tag", {{"ern", ern}, {"key", key}});
    }

    // -- messages -----------------------------------------------------------------------------------

    std::string Ens::PublishMessage(const std::string &topicErn, const std::string &body, const PublishMessageOptions &options) const {

        boost::json::object payload{
                {"ern", topicErn},
                {"body", body},
                {"attributes", COM::VariantMapToJson(options.attributes)},
        };
        // Left out entirely when there is nothing to say about it, so the topic's own default is
        // what applies rather than an empty string the server would have to interpret.
        if (!options.priority.empty()) payload["priority"] = options.priority;

        return TextOf("publish-message", payload, "messageId");
    }

    Page<Message> Ens::ListMessages(const std::string &topicErn, const PageOptions &options) const {
        auto payload = PagePayload(options, "created");
        payload["topicErn"] = topicErn;
        return ToPage<Message>(Call("list-messages", payload), "messages", ToMessage);
    }

    MessageCount Ens::GetMessageCount(const std::string &ern) const {
        return ToMessageCount(Call("get-message-count", {{"ern", ern}}));
    }

    MessageAttribute Ens::GetMessageAttribute(const std::string &messageId, const std::string &key) const {
        return ToMessageAttribute(Call("get-message-attribute", {{"messageId", messageId}, {"key", key}}));
    }

    MessageAttribute Ens::SetMessageAttribute(const std::string &messageId, const std::string &key, const COM::Variant &value) const {
        const boost::json::object payload{{"messageId", messageId}, {"key", key}, {"value", value.ToJson()}};
        return ToMessageAttribute(Call("set-message-attribute", payload));
    }

    // -- subscriptions ------------------------------------------------------------------------------

    COM::SubscribeResult Ens::Subscribe(const std::string &topicErn, const std::string &targetErn, const std::string &targetType,
                                        const std::map<std::string, std::string> &filter) const {
        boost::json::object payload{{"sourceErn", topicErn}, {"type", targetType}, {"targetErn", targetErn}};
        if (!filter.empty()) payload["filter"] = filterOf(filter);
        return COM::ToSubscribeResult(Call("subscribe", payload));
    }

    COM::Subscription Ens::SetSubscriptionStatus(const std::string &ern, const std::string &status) const {
        return COM::ToSubscription(Call("set-subscription-status", {{"ern", ern}, {"status", status}}));
    }

    COM::Subscription Ens::SetSubscriptionFilter(const std::string &ern, const std::map<std::string, std::string> &filter) const {
        // Sent even when empty, unlike Subscribe() above: here {} is the instruction to remove the
        // filter, and a request without the field is refused.
        return COM::ToSubscription(Call("set-subscription-filter", {{"ern", ern}, {"filter", filterOf(filter)}}));
    }

    void Ens::Unsubscribe(const std::string &ern) const {
        std::ignore = Call("unsubscribe", {{"ern", ern}});
    }

    std::vector<COM::Subscription> Ens::ListSubscriptions(const std::string &topicErn) const {
        std::vector<COM::Subscription> subscriptions;
        for (const auto &document: Json::Documents(Call("list-subscriptions", {{"topicErn", topicErn}}), "subscriptions")) {
            subscriptions.push_back(COM::ToSubscription(document));
        }
        return subscriptions;
    }

    std::vector<EmailDelivery> Ens::ListEmails(const std::string &topicErn, const ListEmailsOptions &options) const {
        const boost::json::object payload{{"topicErn", topicErn}, {"status", options.status}, {"limit", options.limit}};
        std::vector<EmailDelivery> emails;
        for (const auto &document: Json::Documents(Call("list-emails", payload), "emails")) {
            emails.push_back(ToEmailDelivery(document));
        }
        return emails;
    }

    // -- monitoring ---------------------------------------------------------------------------------

    boost::json::object Ens::Metrics() const {
        return Call("get-metrics");
    }

}// namespace Euclid::CDK::ENS
