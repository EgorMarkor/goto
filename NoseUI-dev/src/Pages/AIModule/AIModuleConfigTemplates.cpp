#include "AIModuleConfigTemplates.h"

QStringList AIModuleConfigTemplates::featuresList = {"W_values", "maxR_detrended", "minR_detrended", "ptp", "mean_diff",
                            "min_diff", "max_diff", "near_W_mean", "cross_correlation", "dR_prev",
                            "kendall_score", "normal_LL", "elevation", "dR_prev_p", "signed_ptp"};

QString AIModuleConfigTemplates::typesString[10] = {
        "LookupTable",
        "LookupTableMixed",
        "BaseMulti",
        "Binary",
        "BinaryLookup",
        "MultiStage",
        "SingleStage",
        "OptFullFixedChannels",
        "OptGreedy",
        "OptGreedyMulticlass"
};

std::map<AIModuleConfigTemplates::Types, QJsonObject> AIModuleConfigTemplates::configs = {
    {
        AIModuleConfigTemplates::LookupTable, {
            {"mode", "train"},
            {"classification", "binary"},
            {"feature_extractor", "SelectiveWindowExtractor"},
            {
                "feature_extractor_params", QJsonObject(
                    {
                        {"selected_indexes", QJsonArray()},
                        {"features_to_compute", QJsonArray()}
                    })
            },
            {"seg_model", "WindowSegModel"},
            {"seg_model_params", QJsonObject({{"W", 150}})},
            {"generate_lookup", "Yes"}
        }
    },
    {
        AIModuleConfigTemplates::LookupTableMixed, {
            {"mode", "train"},
            {"classification", "multiclass"},
            {"feature_extractor", "SelectiveWindowExtractor"},
            {
                "feature_extractor_params", QJsonObject(
                        {
                            {"selected_indexes", QJsonArray()},
                            {"features_to_compute", QJsonArray()}
                        })
            },
            {"seg_model", "WindowSegModel"},
            {"seg_model_params", QJsonObject({{"W", 150}})},
            {"generate_lookup", "Yes"}
        }
    },
    {
        AIModuleConfigTemplates::BaseMulti, {
            {"classification", "multiclass"},
            {"seg_model", "BaseSegModel"},
            {"seg_model_params", QJsonObject()},
            {"feature_extractor", "BaseExtractor"},
            {
                "feature_extractor_params", QJsonObject(
                    {
                        { "selected_indexes", QJsonArray()}
                    })
            },
            {"model", "BasicLDAModel"},
            {"model_params", QJsonObject({
                {"n_components", 2}
            })},
            {"train_sources", QJsonArray()},
            {"test_sources", QJsonArray()}
        }
    },
    {
        AIModuleConfigTemplates::Binary, {
            {"classification", "binary"},
            {"feature_extractor", "SelectiveWindowExtractor"},
            {
                "feature_extractor_params", QJsonObject({
                    {"selected_indexes", QJsonArray()},
                    {"features_to_compute", QJsonArray()}
                })
            },
            {"seg_model", "WindowSegModel"},
            {"seg_model_params", QJsonObject({{"W", 150}})},
            {"model", "XGBoostClassifierModel"},
            {
                "model_params", QJsonObject({
                    {"max_depth", 8},
                    {"n_estimators", 2000},
                    {"prob_threshold", 0.3}
                })
            },
            {"train_sources", QJsonArray()},
            {"test_sources", QJsonArray()},
            {"save_svg", "Yes"},
            {"save_dot_plot", "Yes"}
        }
    },
    {
        AIModuleConfigTemplates::BinaryLookup, {
            {"classification", "binary"},
            {"feature_extractor", "LookUpTableExtractor"},
            {
                "feature_extractor_params", QJsonObject({
                    {"selected_indexes", QJsonArray()},
                    {"features_to_compute", QJsonArray()},
                    {"labeling", "binary"},
                    {"lookup_table_path", ""}
                })
            },
            {"seg_model", "WindowSegModel"},
            {"seg_model_params", QJsonObject({{"W", 150}})},
            {"model", "XGBoostClassifierModel"},
            {
                "model_params", QJsonObject({
                    {"max_depth", 8},
                    {"n_estimators", 2000},
                    {"prob_threshold", 0.3}
                })
            },
            {"train_sources", QJsonArray()},
            {"test_sources", QJsonArray()},
            {"save_svg", "Yes"},
            {"save_dot_plot", "Yes"}
        }
    },
    {
        AIModuleConfigTemplates::MultiStage, {
            {"classification", "multistaged"},
            {"seg_model", "WindowSegModel"},
            {"seg_model_params", QJsonObject({{"W", 150}})},
            {
                "multistaged", QJsonObject({
                    {"binary_model_path", ""},
                    {"multi_model_path", ""},
                    {"window_gas_l", 15},
                    {"window_gas_r", 7},
                    {"window_air", 35},
                    {"threshold", 3}
                })
            },
            {"save_svg", "Yes"},
            {"save_dot_plot", "Yes"},
            {"save_report", "Yes"},
            {"use_fake_window", false}
        }
    },
    {
        AIModuleConfigTemplates::SingleStage, {
            {"classification", "binary"},
            {"seg_model", "WindowSegModel"},
            {"seg_model_params", QJsonObject({{"W", 150}})},
            {"singlestaged", QJsonObject({{"model_path", ""}})},
            {"save_svg", "Yes"},
            {"save_dot_plot", "Yes"},
            {"use_fake_window", false}
        }
    },
    {
        AIModuleConfigTemplates::OptFullFixedChannels, {
            {"parameters_optimization", "full_search_optimization"},
            {"metric", "recall"},
            {
                "feature_extractor_params", QJsonObject({
                    {"selected_indexes", QJsonArray()},
                    {"selected_features", QJsonArray()},
                    {"fixed_indexes", QJsonArray()},
                    {"fixed_features", QJsonArray()},
                    {"only_indexes", "Yes"},
                    {"only_features", "No"},
                    {"lookup_table_path", ""}
                })
            },
            {"classification", "binary"},
            {"model", "XGBoostClassifierModel"},
            {
                "model_params", QJsonObject({
                    {"max_depth", 8},
                    {"n_estimators", 2000},
                    {"prob_threshold", 0.3}
                })
            },
            {"number_of_best_combinations", 5},
            {"train_sources", QJsonArray()},
            {"test_sources", QJsonArray()},
            {"validation_sources", QJsonArray()}
        }
    },
    {
        AIModuleConfigTemplates::OptGreedy, {
            {"parameters_optimization", "greedy_inclusion_optimization"},
            {"metric", "avg_with_first_stats"},
            {"metric_threshold", 0.0001},
            {"metric_variants", QJsonArray({"recall", "macro_avg", "avg_with_first_stats"})},
            {
                "feature_extractor_params", QJsonObject(
                    {
                        {"selected_indexes",QJsonArray()},
                        {"selected_features", QJsonArray()},
                        {"fixed_indexes", QJsonArray()},
                        {"fixed_features", QJsonArray()},
                        {"only_indexes", "No"},
                        {"only_features", "No"},
                        {"lookup_table_path", ""}
                    })
            },
            {"classification", "binary"},
            {"model", "XGBoostClassifierModel"},
            {
                "model_params", QJsonObject({
                    {"max_depth", 8},
                    {"n_estimators", 2000},
                    {"prob_threshold", 0.3}
                })
            },
            {"number_of_best_combinations", 10},
            {"train_sources", QJsonArray()},
            {"test_sources", QJsonArray()}
        }
    },
    {
        AIModuleConfigTemplates::OptGreedyMulticlass, {
            {"parameters_optimization", "greedy_inclusion_optimization"},
            {"metric", "avg_with_first_stats"},
            {"metric_threshold", 0.0001},
            {"metric_variants", QJsonArray({"recall", "macro_avg", "avg_with_first_stats"})},
            {
                "feature_extractor_params", QJsonObject({
                    {"labeling", "multiclass"},
                    {"selected_indexes", QJsonArray()},
                    {"selected_features", QJsonArray()},
                    {"fixed_indexes", QJsonArray()},
                    {"fixed_features", QJsonArray()},
                    {"only_indexes", "No"},
                    {"only_features", "No"},
                    {"lookup_table_path", ""}
                })
            },
            {"classification", "multiclass"},
            {"seg_model", "WindowSegModel"},
            {"seg_model_params", QJsonObject({{"W", 150}})},
            {"model", "XGBoostClassifierModel"},
            {
                "model_params", QJsonObject({
                    {"max_depth", 8},
                    {"n_estimators", 2000},
                    {"prob_threshold", 0.3}
                })
            },
            {"number_of_best_combinations", 10},
            {"train_sources", QJsonArray()},
            {"test_sources", QJsonArray()}
        }
    }
};
