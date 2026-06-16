import { getStatusLabel, getStatusTone } from '../constants/statusLabels';

function StatusBadge({ status }) {
  const tone = getStatusTone(status);

  return (
    <span className={`status-badge status-badge--${tone}`}>
      {getStatusLabel(status)}
    </span>
  );
}

export default StatusBadge;
