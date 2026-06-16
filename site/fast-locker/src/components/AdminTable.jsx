function AdminTable({ columns, data }) {
  if (!data || data.length === 0) {
    return (
      <div className="empty-state">
        <h3>Nenhum registro encontrado</h3>
        <p>Ajuste o cadastro ou aguarde novos dados chegarem ao painel.</p>
      </div>
    );
  }

  return (
    <div className="admin-table-wrap">
      <table className="admin-table">
        <thead>
          <tr>
            {columns.map((column) => (
              <th key={column.key}>
                {column.label}
              </th>
            ))}
          </tr>
        </thead>

        <tbody>
          {data.map((item, index) => (
            <tr key={item.id || `${index}-${columns[0]?.key || 'row'}`}>
              {columns.map((column) => (
                <td key={column.key}>
                  {column.render
                    ? column.render(item)
                    : item[column.key] || '-'}
                </td>
              ))}
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  );
}

export default AdminTable;
