#pragma once

#include <QAbstractListModel>
#include <QObject>
#include <QVariantList>
#include <QVector>

struct SeaNode {
    int id = 0;
    QVector<int> keys;
    double x = 0;
    double y = 0;
    double width = 0;
    bool is_rect = false;
    bool is_red = false;
    bool rb_mode = false;
};

struct SeaEdge {
    double x1 = 0;
    double y1 = 0;
    double x2 = 0;
    double y2 = 0;
};

class NodeModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        KeysRole,
        XRole,
        YRole,
        WidthRole,
        IsRectRole,
        IsRedRole,
        RbModeRole,
        HighlightRole,
        SinkRole,
        OpacityRole
    };

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void reset(const QVector<SeaNode>& nodes);
    void update(int id, double x, double y, bool is_red);
    void append(const SeaNode& node, double opacity);
    void set_opacity(int id, double value);
    void set_highlight(int id, bool on);
    void set_sink(int id, double value);
    void remove(int id);

private:
    int row_of(int id) const;
    void touch(int row, int role);

    struct Row {
        SeaNode node;
        bool highlight = false;
        double sink = 0;
        double opacity = 1;
    };

    QVector<Row> rows_;
};

class EdgeModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles {
        X1Role = Qt::UserRole + 1,
        Y1Role,
        X2Role,
        Y2Role,
        OpacityRole
    };

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void reset(const QVector<SeaEdge>& edges, double opacity);
    void set_opacity(double value);

private:
    struct Row {
        SeaEdge edge;
        double opacity = 1;
    };

    QVector<Row> rows_;
};

class SeaBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool animating READ animating WRITE set_animating NOTIFY animating_changed)
    Q_PROPERTY(QVariantList krakens READ krakens NOTIFY krakens_changed)
    Q_PROPERTY(QVariantList flies READ flies NOTIFY flies_changed)
    Q_PROPERTY(NodeModel* nodes READ nodes CONSTANT)
    Q_PROPERTY(EdgeModel* edges READ edges CONSTANT)

public:
    explicit SeaBridge(QObject* parent = nullptr);

    bool animating() const;
    void set_animating(bool on);
    QVariantList krakens() const;
    QVariantList flies() const;
    NodeModel* nodes();
    EdgeModel* edges();

    void reset(const QVector<SeaNode>& nodes, const QVector<SeaEdge>& edges);
    void spawn_kraken(double x, double y, int victim_id);
    void spawn_fly(double x1, double y1, double x2, double y2, const QString& text);

    Q_INVOKABLE void node_clicked(int key);
    Q_INVOKABLE void set_sink(int id, double value);
    Q_INVOKABLE void kraken_done();
    Q_INVOKABLE void remove_kraken(int id);
    Q_INVOKABLE void remove_fly(int id);

signals:
    void animating_changed();
    void krakens_changed();
    void flies_changed();
    void key_clicked(int key);
    void kraken_finished();

private:
    NodeModel nodes_;
    EdgeModel edges_;
    QVariantList krakens_;
    QVariantList flies_;
    bool animating_ = true;
    int next_event_id_ = 1;
};
