#include "sea_bridge.h"

#include <QModelIndex>

int NodeModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(rows_.size());
}

QVariant NodeModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= static_cast<int>(rows_.size())) {
        return QVariant();
    }
    const Row& row = rows_[index.row()];
    switch (role) {
    case IdRole: return row.node.id;
    case KeysRole: {
        QVariantList keys;
        for (int key : row.node.keys) keys.push_back(key);
        return keys;
    }
    case XRole: return row.node.x;
    case YRole: return row.node.y;
    case WidthRole: return row.node.width;
    case IsRectRole: return row.node.is_rect;
    case IsRedRole: return row.node.is_red;
    case RbModeRole: return row.node.rb_mode;
    case HighlightRole: return row.highlight;
    case SinkRole: return row.sink;
    case OpacityRole: return row.opacity;
    default: return QVariant();
    }
}

QHash<int, QByteArray> NodeModel::roleNames() const {
    return {
        {IdRole, "nid"},
        {KeysRole, "keys"},
        {XRole, "nx"},
        {YRole, "ny"},
        {WidthRole, "nwidth"},
        {IsRectRole, "is_rect"},
        {IsRedRole, "is_red"},
        {RbModeRole, "rb_mode"},
        {HighlightRole, "highlight"},
        {SinkRole, "sink"},
        {OpacityRole, "nopacity"}
    };
}

void NodeModel::reset(const QVector<SeaNode>& nodes) {
    beginResetModel();
    rows_.clear();
    for (const SeaNode& node : nodes) {
        Row row;
        row.node = node;
        rows_.push_back(row);
    }
    endResetModel();
}

void NodeModel::update(int id, double x, double y, bool is_red) {
    int row = row_of(id);
    if (row < 0) return;
    rows_[row].node.x = x;
    rows_[row].node.y = y;
    rows_[row].node.is_red = is_red;
    touch(row, XRole);
    touch(row, YRole);
    touch(row, IsRedRole);
}

void NodeModel::append(const SeaNode& node, double opacity) {
    beginInsertRows(QModelIndex(), static_cast<int>(rows_.size()),
                  static_cast<int>(rows_.size()));
    Row row;
    row.node = node;
    row.opacity = opacity;
    rows_.push_back(row);
    endInsertRows();
}

void NodeModel::set_opacity(int id, double value) {
    int row = row_of(id);
    if (row < 0) return;
    rows_[row].opacity = value;
    touch(row, OpacityRole);
}

void NodeModel::set_highlight(int id, bool on) {
    int row = row_of(id);
    if (row < 0) return;
    rows_[row].highlight = on;
    touch(row, HighlightRole);
}

void NodeModel::set_sink(int id, double value) {
    int row = row_of(id);
    if (row < 0) return;
    rows_[row].sink = value;
    touch(row, SinkRole);
}

void NodeModel::remove(int id) {
    int row = row_of(id);
    if (row < 0) return;
    beginRemoveRows(QModelIndex(), row, row);
    rows_.removeAt(row);
    endRemoveRows();
}

int NodeModel::row_of(int id) const {
    for (int i = 0; i < static_cast<int>(rows_.size()); ++i) {
        if (rows_[i].node.id == id) return i;
    }
    return -1;
}

void NodeModel::touch(int row, int role) {
    QModelIndex idx = index(row, 0);
    emit dataChanged(idx, idx, {role});
}

int EdgeModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(rows_.size());
}

QVariant EdgeModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= static_cast<int>(rows_.size())) {
        return QVariant();
    }
    const Row& row = rows_[index.row()];
    switch (role) {
    case X1Role: return row.edge.x1;
    case Y1Role: return row.edge.y1;
    case X2Role: return row.edge.x2;
    case Y2Role: return row.edge.y2;
    case OpacityRole: return row.opacity;
    default: return QVariant();
    }
}

QHash<int, QByteArray> EdgeModel::roleNames() const {
    return {
        {X1Role, "x1"},
        {Y1Role, "y1"},
        {X2Role, "x2"},
        {Y2Role, "y2"},
        {OpacityRole, "eopacity"}
    };
}

void EdgeModel::reset(const QVector<SeaEdge>& edges, double opacity) {
    beginResetModel();
    rows_.clear();
    for (const SeaEdge& edge : edges) {
        Row row;
        row.edge = edge;
        row.opacity = opacity;
        rows_.push_back(row);
    }
    endResetModel();
}

void EdgeModel::set_opacity(double value) {
    if (rows_.isEmpty()) return;
    for (Row& row : rows_) row.opacity = value;
    emit dataChanged(index(0, 0), index(static_cast<int>(rows_.size()) - 1, 0),
                     {OpacityRole});
}

SeaBridge::SeaBridge(QObject* parent) : QObject(parent) {
}

bool SeaBridge::animating() const {
    return animating_;
}

void SeaBridge::set_animating(bool on) {
    if (animating_ == on) return;
    animating_ = on;
    emit animating_changed();
}

QVariantList SeaBridge::krakens() const {
    return krakens_;
}

QVariantList SeaBridge::flies() const {
    return flies_;
}

NodeModel* SeaBridge::nodes() {
    return &nodes_;
}

EdgeModel* SeaBridge::edges() {
    return &edges_;
}

void SeaBridge::reset(const QVector<SeaNode>& nodes, const QVector<SeaEdge>& edges) {
    krakens_.clear();
    flies_.clear();
    emit krakens_changed();
    emit flies_changed();
    nodes_.reset(nodes);
    edges_.reset(edges, 1.0);
}

void SeaBridge::spawn_kraken(double x, double y, int victim_id) {
    QVariantMap event;
    event["id"] = next_event_id_++;
    event["x"] = x;
    event["y"] = y;
    event["victim"] = victim_id;
    krakens_.push_back(event);
    emit krakens_changed();
}

void SeaBridge::spawn_fly(double x1, double y1, double x2, double y2,
                          const QString& text) {
    QVariantMap event;
    event["id"] = next_event_id_++;
    event["x1"] = x1;
    event["y1"] = y1;
    event["x2"] = x2;
    event["y2"] = y2;
    event["text"] = text;
    flies_.push_back(event);
    emit flies_changed();
}

void SeaBridge::node_clicked(int key) {
    emit key_clicked(key);
}

void SeaBridge::set_sink(int id, double value) {
    nodes_.set_sink(id, value);
}

void SeaBridge::kraken_done() {
    emit kraken_finished();
}

void SeaBridge::remove_kraken(int id) {
    for (int i = 0; i < static_cast<int>(krakens_.size()); ++i) {
        if (krakens_[i].toMap()["id"].toInt() == id) {
            krakens_.removeAt(i);
            emit krakens_changed();
            return;
        }
    }
}

void SeaBridge::remove_fly(int id) {
    for (int i = 0; i < static_cast<int>(flies_.size()); ++i) {
        if (flies_[i].toMap()["id"].toInt() == id) {
            flies_.removeAt(i);
            emit flies_changed();
            return;
        }
    }
}
