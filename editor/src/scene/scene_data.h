#pragma once
#include <QMap>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QVector>
#include <optional>

class SEntity;

struct SSceneTextureReference {
	QRectF position; // Position and size in the level
	QString atlas_path;
	int texture_index; // Index in the atlas
};

enum class ELayerType { Logic, Tilemap };

class ILayer {
  public:
	virtual ~ILayer(){};
	virtual void serialize(QDataStream &stream) const = 0;
	virtual void deserialize(QDataStream &stream) = 0;
	virtual ELayerType layer_type() const = 0;
};

struct STilemapLayer : public ILayer {
	void serialize(QDataStream &stream) const override;
	void deserialize(QDataStream &stream) override;
	inline ELayerType layer_type() const override { return ELayerType::Tilemap; }

	QString atlas_full_path;
	QVector<SSceneTextureReference> texture_references;
};

struct SLogicLayer : public ILayer {
	void serialize(QDataStream &stream) const override;
	void deserialize(QDataStream &stream) override;
	inline ELayerType layer_type() const override { return ELayerType::Logic; }

	std::vector<SEntity> entities;
};

struct SLayerData {
	QString atlas_full_path;
	bool is_logic;
	QVector<SSceneTextureReference> texture_references;
};

class SSceneData {
  public:
	SSceneData() = default;
	~SSceneData(){};
	SSceneData(SSceneData &&) noexcept;
	SSceneData &operator=(SSceneData &&);
	SSceneData(const SSceneData &other);
	SSceneData &operator=(const SSceneData &other);
	void add_texture(int layer_index, const SSceneTextureReference &ref);
	void remove_texture(int layer_index, const QPointF &position);
	void remove_texture(int layer_index, const SSceneTextureReference &ref);
	void add_tilemap_layer(const QString &atlas_full_path);
	void add_empty_logic_layer();
	// This DOES NOT remove the dependant texture references!!!
	void remove_tilemap_layer(const QString &atlas_full_path);
	bool remove_layer(int layer_index);
	bool move_layer(int from_index, int to_index);
	void clear_layers();
	void clear();
	inline const std::vector<std::shared_ptr<ILayer>> &layers() const { return m_Layers; }
	bool save(const QString &file_path);
	bool load(const QString &file_path);
	static std::optional<SSceneData> load_from_path(const QString &file_path);

	inline const QString &full_path() const { return m_FullPath; }
	QStringList atlas_base_paths() const;

  private:
	std::vector<std::shared_ptr<ILayer>> m_Layers{};
	QString m_FullPath;
};
